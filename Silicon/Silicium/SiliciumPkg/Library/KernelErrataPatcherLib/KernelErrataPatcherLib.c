/**
  Based on https://github.com/SamuelTulach/rainbow

  Copyright (c) 2021 Samuel Tulach
  Copyright (c) 2022-2023 DuoWoA authors

  SPDX-License-Identifier: MIT
**/

#include <Library/DebugLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/ErrataPatchesLib.h>
#include <Library/PerformanceLib.h>

#include "KernelErrataPatcherLib.h"

#define EBS_MAP_BUFFER_MIN_SIZE  0x8000
#define EBS_MAP_BUFFER_MAX_SIZE  0x10000

//
// Global Variables
//
STATIC EFI_EXIT_BOOT_SERVICES  mOriginalEfiExitBootServices;
STATIC VOID                   *mEbsMapBuffer;
STATIC UINTN                   mEbsMapBufferCapacity;
STATIC EFI_PHYSICAL_ADDRESS    mPatchedImageBase;
STATIC UINTN                   mPatchedImageLength;
STATIC BOOLEAN                 mImagePatched;

STATIC
VOID
UpdateBootServicesExitHook (
  IN EFI_EXIT_BOOT_SERVICES  Target
  )
{
  gBS->ExitBootServices = Target;
  gBS->Hdr.CRC32        = 0;
  gBS->CalculateCrc32 (gBS, sizeof (EFI_BOOT_SERVICES), &gBS->Hdr.CRC32);
}

VOID
GetEbsScratchMemoryMapBuffer (
  OUT VOID  **Buffer,
  OUT UINTN  *BufferSize
  )
{
  if (Buffer != NULL) {
    *Buffer = mEbsMapBuffer;
  }

  if (BufferSize != NULL) {
    *BufferSize = mEbsMapBufferCapacity;
  }
}

EFI_STATUS
EFIAPI
KernelErrataPatcherExitBootServices (
  IN EFI_HANDLE           ImageHandle,
  IN UINTN                MapKey,
  IN EFI_PHYSICAL_ADDRESS EbsReturnAddress)
{
  EFI_STATUS            Status;
  EFI_STATUS            EbsStatus;
  EFI_PHYSICAL_ADDRESS  WinloadBase;
  UINTN                 WinloadLength;
  UINT8                *TransferToKernelShellCode;
  UINTN                 TransferToKernelShellCodeSize;
  BOOLEAN               Unprotected;

  WinloadBase                   = 0;
  WinloadLength                 = 0;
  TransferToKernelShellCode     = NULL;
  TransferToKernelShellCodeSize = 0;
  Unprotected                   = FALSE;

  if (mImagePatched &&
      EbsReturnAddress >= mPatchedImageBase &&
      EbsReturnAddress < mPatchedImageBase + mPatchedImageLength) {
    WinloadBase   = mPatchedImageBase;
    WinloadLength = mPatchedImageLength;
    DEBUG ((
      EFI_D_INFO,
      "%a: Retry for already-patched image [0x%llx, +0x%lx), x30=0x%llx\n",
      __FUNCTION__,
      (UINT64)WinloadBase,
      (UINT64)WinloadLength,
      (UINT64)EbsReturnAddress
      ));
  } else {
    // Locate Winload/Winresume Memory Range Safely (zero heap allocations)
    Status = LocateWinloadMemoryRange (EbsReturnAddress, &WinloadBase, &WinloadLength);
    if (EFI_ERROR (Status)) {
      DEBUG ((
        EFI_D_WARN,
        "%a: Skipping patch (ImageHandle=%p, x30=0x%llx, Status=%r)\n",
        __FUNCTION__,
        ImageHandle,
        (UINT64)EbsReturnAddress,
        Status
        ));
      goto exit;
    }

    // Unprotect winload/winresume
    Status = SetWinloadProtection (WinloadBase, WinloadLength, FALSE);
    if (EFI_ERROR (Status)) {
      DEBUG ((EFI_D_ERROR, "%a: Failed to Unprotect Winload! Status = %r\n", __FUNCTION__, Status));
      goto reprotect;
    }
    Unprotected = TRUE;

    // Apply Platform Errata Patches
    Status = ApplyPlatformErrataPatches (WinloadBase, WinloadLength);
    if (EFI_ERROR (Status)) {
      DEBUG ((EFI_D_ERROR, "%a: ApplyPlatformErrataPatches failed! Status = %r\n", __FUNCTION__, Status));
      goto reprotect;
    }

    // Get Platform Shell Code
    GetPlatformTransferToKernelShellCode (&TransferToKernelShellCode, &TransferToKernelShellCodeSize);
    if (TransferToKernelShellCode != NULL && TransferToKernelShellCodeSize != 0) {
      // Inject Shell Code (EFI_NOT_FOUND is expected for winresume.efi)
      Status = PatchOsLoaderArm64TransferToKernel (WinloadBase, WinloadLength, TransferToKernelShellCode, TransferToKernelShellCodeSize);
      if (EFI_ERROR (Status)) {
        DEBUG ((EFI_D_WARN, "%a: TransferToKernel shellcode not injected (Status = %r)\n", __FUNCTION__, Status));
      }
    }

    mPatchedImageBase   = WinloadBase;
    mPatchedImageLength = WinloadLength;
    mImagePatched       = TRUE;

reprotect:
    if (Unprotected) {
      Status = SetWinloadProtection (WinloadBase, WinloadLength, TRUE);
      if (EFI_ERROR (Status)) {
        DEBUG ((EFI_D_ERROR, "%a: Failed to Protect Winload! Status = %r\n", __FUNCTION__, Status));
      }
    }
  }

exit:
  // Restore Original EBS before invoking it; preserve caller MapKey untouched
  UpdateBootServicesExitHook (mOriginalEfiExitBootServices);

  // Call Original EBS
  EbsStatus = mOriginalEfiExitBootServices (ImageHandle, MapKey);
  if (EFI_ERROR (EbsStatus)) {
    // Re-install hook so loader retries remain intercepted and idempotent
    UpdateBootServicesExitHook (ExitBootServicesWrapper);
    DEBUG ((EFI_D_WARN, "%a: Original ExitBootServices returned %r; hook re-installed\n", __FUNCTION__, EbsStatus));
  }

  return EbsStatus;
}

VOID
EFIAPI
ReadyToBootHandler (
  IN EFI_EVENT  Event,
  IN VOID      *Context)
{
  EFI_STATUS  Status;
  UINTN       ProbeSize;
  UINTN       MapKey;
  UINTN       DescriptorSize;
  UINT32      DescriptorVersion;
  UINTN       DesiredSize;

  // Pre-allocate scratch buffer for GetMemoryMap inside EBS hook
  if (mEbsMapBuffer == NULL) {
    ProbeSize      = 0;
    DescriptorSize = 0;
    Status         = gBS->GetMemoryMap (&ProbeSize, NULL, &MapKey, &DescriptorSize, &DescriptorVersion);

    if (Status == EFI_BUFFER_TOO_SMALL && ProbeSize > 0) {
      UINTN  Extra = (DescriptorSize != 0) ? (DescriptorSize * 64) : 0x2000;
      DesiredSize  = (ProbeSize <= MAX_UINTN - Extra) ? (ProbeSize + Extra) : EBS_MAP_BUFFER_MAX_SIZE;
    } else {
      DesiredSize = EBS_MAP_BUFFER_MIN_SIZE;
    }

    if (DesiredSize < EBS_MAP_BUFFER_MIN_SIZE) {
      DesiredSize = EBS_MAP_BUFFER_MIN_SIZE;
    } else if (DesiredSize > EBS_MAP_BUFFER_MAX_SIZE) {
      DesiredSize = EBS_MAP_BUFFER_MAX_SIZE;
    }

    Status = gBS->AllocatePool (EfiBootServicesData, DesiredSize, &mEbsMapBuffer);
    if (!EFI_ERROR (Status) && mEbsMapBuffer != NULL) {
      mEbsMapBufferCapacity = DesiredSize;
      DEBUG ((EFI_D_INFO, "%a: Pre-allocated EBS memory map buffer = 0x%lx bytes\n", __FUNCTION__, (UINT64)mEbsMapBufferCapacity));
    } else {
      mEbsMapBuffer         = NULL;
      mEbsMapBufferCapacity = 0;
      DEBUG ((EFI_D_WARN, "%a: Failed to pre-allocate EBS memory map buffer! Status = %r\n", __FUNCTION__, Status));
    }
  }

  // Save Original EBS and Hook into EBS
  if (mOriginalEfiExitBootServices == NULL) {
    mOriginalEfiExitBootServices = gBS->ExitBootServices;
  }
  UpdateBootServicesExitHook (ExitBootServicesWrapper);

  // Close Event
  gBS->CloseEvent (Event);
}

EFI_STATUS
EFIAPI
KernelErrataPatcherLibConstructor (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE *SystemTable)
{
  EFI_STATUS Status;
  EFI_EVENT  ReadyToBootEvent;

  // Create Ready To Boot Event
  Status = gBS->CreateEventEx (EVT_NOTIFY_SIGNAL, TPL_CALLBACK, ReadyToBootHandler, NULL, &gEfiEventReadyToBootGuid, &ReadyToBootEvent);
  if (EFI_ERROR (Status)) {
    DEBUG ((EFI_D_ERROR, "%a: Failed to Create Ready To Boot Event! Status = %r\n", __FUNCTION__, Status));
    return EFI_SUCCESS;
  }

  // Locate Memory Attribute Protocol
  return LocateMemoryAttributeProtocol ();
}
