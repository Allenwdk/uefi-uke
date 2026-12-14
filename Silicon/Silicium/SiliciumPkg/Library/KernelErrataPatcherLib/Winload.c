/**
  Based on https://github.com/SamuelTulach/rainbow

  Copyright (c) 2021 Samuel Tulach
  Copyright (c) 2022-2023 DuoWoA authors

  SPDX-License-Identifier: MIT
**/

#include <Uefi.h>
#include <IndustryStandard/PeImage.h>

#include <Library/DebugLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/CacheMaintenanceLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/AssemblyUtilsLib.h>

#include "KernelErrataPatcherLib.h"
#include "Winload.h"

#ifndef IMAGE_SUBSYSTEM_WINDOWS_BOOT_APPLICATION
#define IMAGE_SUBSYSTEM_WINDOWS_BOOT_APPLICATION  16
#endif

STATIC
BOOLEAN
ValidatePeCoffImageCommon (
  IN  EFI_PHYSICAL_ADDRESS  ImageBase,
  IN  UINTN                 ReadableBytes,
  IN  EFI_PHYSICAL_ADDRESS  EbsReturnAddress,
  IN  BOOLEAN               RequireReturnAddress,
  OUT UINTN                *ValidatedImageSize,
  OUT UINT16               *Subsystem OPTIONAL
  )
{
  CONST EFI_IMAGE_DOS_HEADER      *DosHeader;
  CONST EFI_IMAGE_NT_HEADERS64    *NtHeader;
  CONST EFI_IMAGE_SECTION_HEADER  *Sections;
  UINT32                           PeOffset;
  UINT32                           SizeOfImage;
  UINTN                            AlignedSize;
  UINTN                            SectionTableOffset;
  UINT16                           NumberOfSections;
  UINTN                            ReturnRva;
  UINT16                           Index;

  if (ImageBase == 0 || ValidatedImageSize == NULL ||
      ReadableBytes < sizeof (EFI_IMAGE_DOS_HEADER) ||
      ReadableBytes > MAX_UINT64 - ImageBase) {
    return FALSE;
  }

  if (RequireReturnAddress &&
      (EbsReturnAddress < ImageBase || EbsReturnAddress >= ImageBase + ReadableBytes)) {
    return FALSE;
  }

  DosHeader = (CONST EFI_IMAGE_DOS_HEADER *)(UINTN)ImageBase;
  if (DosHeader->e_magic != EFI_IMAGE_DOS_SIGNATURE) {
    return FALSE;
  }

  PeOffset = DosHeader->e_lfanew;
  if (PeOffset < sizeof (EFI_IMAGE_DOS_HEADER) ||
      PeOffset > ReadableBytes - sizeof (EFI_IMAGE_NT_HEADERS64)) {
    return FALSE;
  }

  NtHeader = (CONST EFI_IMAGE_NT_HEADERS64 *)(UINTN)(ImageBase + PeOffset);
  if (NtHeader->Signature != EFI_IMAGE_NT_SIGNATURE) {
    return FALSE;
  }

  if (NtHeader->FileHeader.Machine != IMAGE_FILE_MACHINE_ARM64 ||
      NtHeader->OptionalHeader.Magic != EFI_IMAGE_NT_OPTIONAL_HDR64_MAGIC) {
    return FALSE;
  }

  SizeOfImage = NtHeader->OptionalHeader.SizeOfImage;
  if (SizeOfImage < MIN_WINLOAD_IMAGE_SIZE || SizeOfImage > MAX_WINLOAD_IMAGE_SIZE) {
    return FALSE;
  }

  AlignedSize = ALIGN_VALUE ((UINTN)SizeOfImage, EFI_PAGE_SIZE);
  if (AlignedSize > ReadableBytes) {
    return FALSE;
  }

  if (RequireReturnAddress && EbsReturnAddress >= ImageBase + SizeOfImage) {
    return FALSE;
  }

  NumberOfSections   = NtHeader->FileHeader.NumberOfSections;
  SectionTableOffset = (UINTN)PeOffset + OFFSET_OF (EFI_IMAGE_NT_HEADERS64, OptionalHeader) +
                       (UINTN)NtHeader->FileHeader.SizeOfOptionalHeader;

  if (NumberOfSections == 0 ||
      SectionTableOffset > ReadableBytes ||
      NumberOfSections > (ReadableBytes - SectionTableOffset) / sizeof (EFI_IMAGE_SECTION_HEADER)) {
    return FALSE;
  }

  ReturnRva = RequireReturnAddress ? (UINTN)(EbsReturnAddress - ImageBase) : 0;
  Sections  = (CONST EFI_IMAGE_SECTION_HEADER *)(UINTN)(ImageBase + SectionTableOffset);

  for (Index = 0; Index < NumberOfSections; Index++) {
    UINTN  SecStart;
    UINTN  SecSize;

    if ((Sections[Index].Characteristics & EFI_IMAGE_SCN_MEM_EXECUTE) == 0) {
      continue;
    }

    SecStart = Sections[Index].VirtualAddress;
    SecSize  = (Sections[Index].Misc.VirtualSize != 0)
                 ? Sections[Index].Misc.VirtualSize
                 : Sections[Index].SizeOfRawData;

    if (SecSize == 0 || SecStart >= AlignedSize || SecSize > AlignedSize - SecStart) {
      continue;
    }

    if (!RequireReturnAddress || (ReturnRva >= SecStart && (ReturnRva - SecStart) < SecSize)) {
      *ValidatedImageSize = AlignedSize;
      if (Subsystem != NULL) {
        *Subsystem = NtHeader->OptionalHeader.Subsystem;
      }
      return TRUE;
    }
  }

  return FALSE;
}

STATIC
BOOLEAN
ValidatePeCoffImageAndExecRva (
  IN  EFI_PHYSICAL_ADDRESS  ImageBase,
  IN  UINTN                 ReadableBytes,
  IN  EFI_PHYSICAL_ADDRESS  EbsReturnAddress,
  OUT UINTN                *ValidatedImageSize
  )
{
  return ValidatePeCoffImageCommon (
           ImageBase,
           ReadableBytes,
           EbsReturnAddress,
           TRUE,
           ValidatedImageSize,
           NULL
           );
}

STATIC
BOOLEAN
IsReadableMemoryMapType (
  IN UINT32   MemoryType,
  IN BOOLEAN  AllowConventional
  )
{
  switch (MemoryType) {
    case EfiLoaderCode:
    case EfiLoaderData:
    case EfiBootServicesCode:
    case EfiBootServicesData:
      return TRUE;
    case EfiConventionalMemory:
      return AllowConventional;
    default:
      return FALSE;
  }
}

STATIC
BOOLEAN
GetReadableDescriptorRange (
  IN  CONST EFI_MEMORY_DESCRIPTOR  *Desc,
  IN  BOOLEAN                       AllowConventional,
  OUT EFI_PHYSICAL_ADDRESS         *Start,
  OUT EFI_PHYSICAL_ADDRESS         *End
  )
{
  UINT64  DescBytes;

  if (Desc == NULL || Start == NULL || End == NULL) {
    return FALSE;
  }

  if (!IsReadableMemoryMapType (Desc->Type, AllowConventional)) {
    return FALSE;
  }

  if ((Desc->Attribute & EFI_MEMORY_RP) != 0 || Desc->NumberOfPages == 0) {
    return FALSE;
  }

  if (Desc->NumberOfPages > (MAX_UINT64 / EFI_PAGE_SIZE)) {
    return FALSE;
  }

  DescBytes = Desc->NumberOfPages * EFI_PAGE_SIZE;
  if (DescBytes > MAX_UINT64 - Desc->PhysicalStart) {
    return FALSE;
  }

  *Start = Desc->PhysicalStart;
  *End   = Desc->PhysicalStart + DescBytes;
  return TRUE;
}

STATIC
VOID
ExpandContiguousReadableRange (
  IN     CONST VOID            *MapBuffer,
  IN     UINTN                  MapSize,
  IN     UINTN                  DescriptorSize,
  IN     BOOLEAN                AllowConventional,
  IN OUT EFI_PHYSICAL_ADDRESS  *RangeStart,
  IN OUT EFI_PHYSICAL_ADDRESS  *RangeEnd
  )
{
  BOOLEAN  Extended;

  do {
    UINTN  Offset;

    Extended = FALSE;
    for (Offset = 0; Offset + DescriptorSize <= MapSize; Offset += DescriptorSize) {
      CONST EFI_MEMORY_DESCRIPTOR  *Desc;
      EFI_PHYSICAL_ADDRESS          DescStart;
      EFI_PHYSICAL_ADDRESS          DescEnd;

      Desc = (CONST EFI_MEMORY_DESCRIPTOR *)((CONST UINT8 *)MapBuffer + Offset);
      if (!GetReadableDescriptorRange (Desc, AllowConventional, &DescStart, &DescEnd)) {
        continue;
      }

      if (DescStart <= *RangeEnd && DescEnd >= *RangeStart) {
        if (DescStart < *RangeStart) {
          *RangeStart = DescStart;
          Extended    = TRUE;
        }

        if (DescEnd > *RangeEnd) {
          *RangeEnd = DescEnd;
          Extended  = TRUE;
        }
      }
    }
  } while (Extended);
}

STATIC
BOOLEAN
IsDuplicateRangeStart (
  IN CONST VOID            *MapBuffer,
  IN UINTN                  LimitOffset,
  IN UINTN                  DescriptorSize,
  IN BOOLEAN                AllowConventional,
  IN EFI_PHYSICAL_ADDRESS   RangeStart
  )
{
  UINTN  Offset;

  for (Offset = 0; Offset + DescriptorSize <= LimitOffset; Offset += DescriptorSize) {
    CONST EFI_MEMORY_DESCRIPTOR  *Desc;
    EFI_PHYSICAL_ADDRESS          DescStart;
    EFI_PHYSICAL_ADDRESS          DescEnd;

    Desc = (CONST EFI_MEMORY_DESCRIPTOR *)((CONST UINT8 *)MapBuffer + Offset);
    if (GetReadableDescriptorRange (Desc, AllowConventional, &DescStart, &DescEnd) &&
        DescStart == RangeStart) {
      return TRUE;
    }
  }

  return FALSE;
}

EFI_STATUS
LocateWinloadInMemoryMap (
  IN  CONST VOID            *MapBuffer,
  IN  UINTN                  MapSize,
  IN  UINTN                  DescriptorSize,
  IN  EFI_PHYSICAL_ADDRESS   EbsReturnAddress,
  OUT EFI_PHYSICAL_ADDRESS  *Base,
  OUT UINTN                 *Length
  )
{
  EFI_PHYSICAL_ADDRESS  PageMask;
  UINTN                 Offset;
  BOOLEAN               FallbackFound;
  EFI_PHYSICAL_ADDRESS  FallbackBase;
  UINTN                 FallbackLength;
  UINT8                 FallbackPriority;

  if (MapBuffer == NULL || MapSize == 0 ||
      DescriptorSize < sizeof (EFI_MEMORY_DESCRIPTOR) ||
      Base == NULL || Length == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  PageMask = ~(EFI_PHYSICAL_ADDRESS)(EFI_PAGE_SIZE - 1);

  //
  // Fast path: locate the merged physically contiguous readable range containing
  // EbsReturnAddress (x30) and scan backward page-by-page to the PE/COFF header.
  //
  if (EbsReturnAddress != 0) {
    for (Offset = 0; Offset + DescriptorSize <= MapSize; Offset += DescriptorSize) {
      CONST EFI_MEMORY_DESCRIPTOR  *Desc;
      EFI_PHYSICAL_ADDRESS          RangeStart;
      EFI_PHYSICAL_ADDRESS          RangeEnd;
      EFI_PHYSICAL_ADDRESS          ScanStart;
      EFI_PHYSICAL_ADDRESS          ScanFloor;
      EFI_PHYSICAL_ADDRESS          Current;

      Desc = (CONST EFI_MEMORY_DESCRIPTOR *)((CONST UINT8 *)MapBuffer + Offset);
      if (!GetReadableDescriptorRange (Desc, TRUE, &RangeStart, &RangeEnd)) {
        continue;
      }

      if (EbsReturnAddress < RangeStart || EbsReturnAddress >= RangeEnd) {
        continue;
      }

      ExpandContiguousReadableRange (MapBuffer, MapSize, DescriptorSize, TRUE, &RangeStart, &RangeEnd);

      ScanStart = EbsReturnAddress & PageMask;
      ScanFloor = (ScanStart > MAX_WINLOAD_IMAGE_SIZE) ? (ScanStart - MAX_WINLOAD_IMAGE_SIZE) : 0;
      if (ScanFloor < RangeStart) {
        ScanFloor = RangeStart;
      }

      for (Current = ScanStart; ; Current -= EFI_PAGE_SIZE) {
        UINTN  ReadableBytes = (UINTN)(RangeEnd - Current);
        UINTN  ImageLength   = 0;

        if (ValidatePeCoffImageAndExecRva (Current, ReadableBytes, EbsReturnAddress, &ImageLength)) {
          *Base   = Current;
          *Length = ImageLength;
          return EFI_SUCCESS;
        }

        if (Current <= ScanFloor || Current < EFI_PAGE_SIZE) {
          break;
        }
      }

      break;
    }
  }

  //
  // Fallback path: scan all merged physically contiguous readable loader ranges
  // (EfiLoaderCode / EfiLoaderData / EfiBootServicesCode / EfiBootServicesData).
  //
  FallbackFound    = FALSE;
  FallbackBase     = 0;
  FallbackLength   = 0;
  FallbackPriority = 0;

  for (Offset = 0; Offset + DescriptorSize <= MapSize; Offset += DescriptorSize) {
    CONST EFI_MEMORY_DESCRIPTOR  *Desc;
    EFI_PHYSICAL_ADDRESS          DescStart;
    EFI_PHYSICAL_ADDRESS          DescEnd;
    EFI_PHYSICAL_ADDRESS          RangeStart;
    EFI_PHYSICAL_ADDRESS          RangeEnd;
    EFI_PHYSICAL_ADDRESS          Current;
    UINT8                         RangePriority;

    Desc = (CONST EFI_MEMORY_DESCRIPTOR *)((CONST UINT8 *)MapBuffer + Offset);
    if (!GetReadableDescriptorRange (Desc, FALSE, &DescStart, &DescEnd)) {
      continue;
    }

    RangeStart = DescStart;
    RangeEnd   = DescEnd;
    ExpandContiguousReadableRange (MapBuffer, MapSize, DescriptorSize, FALSE, &RangeStart, &RangeEnd);

    if (DescStart != RangeStart ||
        IsDuplicateRangeStart (MapBuffer, Offset, DescriptorSize, FALSE, RangeStart)) {
      continue;
    }

    RangePriority = (Desc->Type == EfiLoaderCode || Desc->Type == EfiLoaderData) ? 1 : 0;

    Current = RangeStart;
    while (Current < RangeEnd && (RangeEnd - Current) >= MIN_WINLOAD_IMAGE_SIZE) {
      UINTN   ReadableBytes = (UINTN)(RangeEnd - Current);
      UINTN   ImageLength   = 0;
      UINT16  Subsystem     = 0;
      UINTN   Step;

      if (ValidatePeCoffImageCommon (Current, ReadableBytes, 0, FALSE, &ImageLength, &Subsystem)) {
        if (Subsystem == IMAGE_SUBSYSTEM_WINDOWS_BOOT_APPLICATION) {
          *Base   = Current;
          *Length = ImageLength;
          return EFI_SUCCESS;
        }

        if (!FallbackFound || RangePriority > FallbackPriority) {
          FallbackFound    = TRUE;
          FallbackBase     = Current;
          FallbackLength   = ImageLength;
          FallbackPriority = RangePriority;
        }

        Step = ImageLength;
      } else {
        Step = EFI_PAGE_SIZE;
      }

      if (Step > RangeEnd - Current) {
        break;
      }
      Current += Step;
    }
  }

  if (FallbackFound) {
    *Base   = FallbackBase;
    *Length = FallbackLength;
    return EFI_SUCCESS;
  }

  return EFI_NOT_FOUND;
}

EFI_STATUS
LocateWinloadMemoryRange (
  IN  EFI_PHYSICAL_ADDRESS  EbsReturnAddress,
  OUT EFI_PHYSICAL_ADDRESS *Base,
  OUT UINTN                *Length)
{
  VOID        *MapBuffer;
  UINTN        MapBufferSize;
  UINTN        MapKey;
  UINTN        DescriptorSize;
  UINT32       DescriptorVersion;
  EFI_STATUS   Status;

  // Verify Parameters
  if (Base == NULL || Length == NULL) {
    return EFI_INVALID_PARAMETER;
  }

  GetEbsScratchMemoryMapBuffer (&MapBuffer, &MapBufferSize);
  if (MapBuffer == NULL || MapBufferSize == 0 || gBS == NULL || gBS->GetMemoryMap == NULL) {
    return EFI_UNSUPPORTED;
  }

  Status = gBS->GetMemoryMap (
                  &MapBufferSize,
                  (EFI_MEMORY_DESCRIPTOR *)MapBuffer,
                  &MapKey,
                  &DescriptorSize,
                  &DescriptorVersion
                  );
  if (EFI_ERROR (Status)) {
    DEBUG ((EFI_D_WARN, "%a: GetMemoryMap failed (Status = %r)\n", __FUNCTION__, Status));
    return Status;
  }

  return LocateWinloadInMemoryMap (
           MapBuffer,
           MapBufferSize,
           DescriptorSize,
           EbsReturnAddress,
           Base,
           Length
           );
}

EFI_STATUS
PatchOsLoaderArm64TransferToKernel (
  IN EFI_PHYSICAL_ADDRESS  Base,
  IN UINT64                Length,
  IN UINT8                *ShellCode,
  IN UINTN                 ShellCodeSize)
{
  EFI_PHYSICAL_ADDRESS  LastBranchAddress;

  // Verify Parameters
  if (Base == 0 || (Base & (ARM64_INSTRUCTION_LENGTH - 1)) != 0 ||
      ShellCode == NULL || ShellCodeSize == 0 ||
      Length < ARM64_TOTAL_INSTRUCTION_LENGTH (2) || Length > MAX_UINT64 - Base) {
    return EFI_INVALID_PARAMETER;
  }

  // Keep both the branch and the instruction after it inside the image.
  LastBranchAddress = Base + Length - ARM64_TOTAL_INSTRUCTION_LENGTH (2);

  // Go thru each Windows Semester
  for (UINT8 i = 0; i < ARRAY_SIZE (WinSemesterData); i++) {
    UINTN  TransferToKernelOffset = 0xC00 + WinSemesterData[i].TransferToKernelOffset;

    if (TransferToKernelOffset < ShellCodeSize || TransferToKernelOffset > LastBranchAddress - Base) {
      continue;
    }

    // Set Transfer To Kernel Details
    EFI_PHYSICAL_ADDRESS  TransferToKernelAddr    = Base + TransferToKernelOffset;
    EFI_PHYSICAL_ADDRESS  NewTransferToKernelAddr = TransferToKernelAddr - ShellCodeSize;

    // Go thru Transfer To Kernel Memory Area
    for (EFI_PHYSICAL_ADDRESS Current = TransferToKernelAddr; Current <= LastBranchAddress; Current += ARM64_INSTRUCTION_LENGTH) {
      UINT32  CurrentInstruction = ARM64_INSTRUCTION (Current);
      UINT32  NextInstruction    = ARM64_INSTRUCTION (Current + ARM64_TOTAL_INSTRUCTION_LENGTH (1));

      // Verify Next Instruction
      if (NextInstruction != WinSemesterData[i].TargetInstruction) {
        continue;
      }

      // Idempotency check: already patched to jump to shellcode
      if (CurrentInstruction == ARM64_BRANCH_LOCATION_INSTRUCTION (Current, NewTransferToKernelAddr) &&
          CompareMem ((CONST VOID *)(UINTN)NewTransferToKernelAddr, (CONST VOID *)ShellCode, ShellCodeSize) == 0) {
        DEBUG ((EFI_D_INFO, "%a: Windows Semester = %a already patched\n", __FUNCTION__, WinSemesterData[i].SemesterName));
        return EFI_SUCCESS;
      }

      // Verify Branch Instruction
      if (CurrentInstruction != ARM64_BRANCH_LOCATION_INSTRUCTION (Current, TransferToKernelAddr)) {
        continue;
      }

      // Copy Shell Code
      CopyMem ((VOID *)(UINTN)NewTransferToKernelAddr, (CONST VOID *)ShellCode, ShellCodeSize);

      // Inject Jump Instruction
      ARM64_INSTRUCTION (Current) = ARM64_BRANCH_LOCATION_INSTRUCTION (Current, NewTransferToKernelAddr);

      // Flush Cache
      WriteBackInvalidateDataCacheRange ((VOID *)(UINTN)NewTransferToKernelAddr, ShellCodeSize);
      InvalidateInstructionCacheRange   ((VOID *)(UINTN)NewTransferToKernelAddr, ShellCodeSize);
      WriteBackInvalidateDataCacheRange ((VOID *)(UINTN)Current, ARM64_INSTRUCTION_LENGTH);
      InvalidateInstructionCacheRange   ((VOID *)(UINTN)Current, ARM64_INSTRUCTION_LENGTH);

      // Print Windows Semester
      DEBUG ((EFI_D_WARN, "%a: Detected Windows Semester = %a\n", __FUNCTION__, WinSemesterData[i].SemesterName));

      return EFI_SUCCESS;
    }
  }

  return EFI_NOT_FOUND;
}
