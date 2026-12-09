// SPDX-License-Identifier: BSD-2-Clause-Patent
/** @file
  Active A/B boot slot GPT guard DXE driver for Xiaomi Pad 7 (SM7675 / uke).

  On ReadyToBoot, checks if the currently active slot (boot_a or boot_b) holds
  a Mu-uke UEFI Android boot image and refreshes ONLY that active boot_* GPT
  entry's A/B bits to prio=3 | active=1 | tries=7 | successful=1 | unbootable=0
  (0x007F << 48) in crash-safe Backup->Primary GPT order when needed.

  Steady-state boots perform zero UFS writes. HyperOS/unknown images are skipped.
**/

#include <Uefi.h>
#include <Guid/EventGroup.h>
#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/DebugLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/PrintLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/UefiDriverEntryPoint.h>
#include <Library/UefiRuntimeServicesTableLib.h>
#include <Protocol/BlockIo.h>

#define UKE_UEFI_TYPES
#include "UkeSlotGuardCore.h"

STATIC EFI_GUID mUkeSlotGuardVarGuid = {
  0x5B2E91C4, 0x7A3D, 0x4E81, { 0xB4, 0x16, 0x2F, 0x9C, 0x6D, 0x83, 0x1E, 0x54 }
};

STATIC BOOLEAN   mSlotGuardRan      = FALSE;
STATIC EFI_EVENT mReadyToBootEvent  = NULL;

STATIC
VOID
PublishSlotGuardStatus (
  IN CONST CHAR8 *Msg
  )
{
  DEBUG ((DEBUG_ERROR, "[UKE-SLOT-GUARD] %a\n", Msg));
  if (gRT == NULL) {
    return;
  }

  (VOID)gRT->SetVariable (
               L"UkeSlotGuard",
               &mUkeSlotGuardVarGuid,
               EFI_VARIABLE_BOOTSERVICE_ACCESS | EFI_VARIABLE_RUNTIME_ACCESS,
               AsciiStrLen (Msg),
               (VOID *)Msg
               );
}

STATIC
CONST CHAR8 *
BootKindToStr (
  IN UKE_BOOTIMG_KIND Kind
  )
{
  switch (Kind) {
    case UkeBootImgUefi:    return "uefi";
    case UkeBootImgHyperOs: return "hyperos";
    default:                return "unknown";
  }
}

STATIC
UINT32
StatusToCompactHex (
  IN EFI_STATUS Status
  )
{
  if (!EFI_ERROR (Status)) {
    return 0U;
  }
  return 0x80000000U | (UINT32)(Status & 0xFFFFU);
}

STATIC
VOID
EFIAPI
OnReadyToBoot (
  IN EFI_EVENT Event,
  IN VOID      *Context
  )
{
  UINTN       HandleCount = 0;
  EFI_HANDLE  *Handles    = NULL;
  UINT8       *PrimHdr    = NULL;
  UINT8       *BakHdr     = NULL;
  UINT8       *BootHdrBuf = NULL;
  UINT8       *Entries    = NULL;
  UINTN       EntriesBufSz;
  CHAR8       Msg[192];
  BOOLEAN     FoundBootLun = FALSE;

  (VOID)Event;
  (VOID)Context;

  if (mSlotGuardRan) {
    return;
  }
  mSlotGuardRan = TRUE;

  if (EFI_ERROR (gBS->LocateHandleBuffer (ByProtocol, &gEfiBlockIoProtocolGuid, NULL, &HandleCount, &Handles)) ||
      Handles == NULL || HandleCount == 0) {
    PublishSlotGuardStatus ("action=no_boot_lun err=no_blkio");
    return;
  }

  EntriesBufSz = (UINTN)UKE_GPT_MAX_ENTRIES * (UINTN)UKE_GPT_ENTRY_SIZE;
  PrimHdr      = AllocateZeroPool (UKE_GPT_SECTOR_SIZE);
  BakHdr       = AllocateZeroPool (UKE_GPT_SECTOR_SIZE);
  BootHdrBuf   = AllocateZeroPool (UKE_GPT_SECTOR_SIZE);
  Entries      = AllocateZeroPool (EntriesBufSz);

  if (PrimHdr == NULL || BakHdr == NULL || BootHdrBuf == NULL || Entries == NULL) {
    PublishSlotGuardStatus ("action=abort_oom");
    goto Done;
  }

  for (UINTN I = 0; I < HandleCount; I++) {
    EFI_BLOCK_IO_PROTOCOL *BlkIo = NULL;
    UINT32                Hsz = 0, Npe = 0;
    UINT64                AltLba = 0, Pelba = 0;
    UINT64                EntryBlocks, BakPelba = 0ULL;
    UINTN                 EntryBytes;
    UKE_GPT_BOOT_INFO     BootA, BootB, ActiveBoot;
    UKE_SLOT              ActiveSlot;
    UKE_BOOTIMG_KIND      ActiveKind = UkeBootImgUnknown;
    CONST CHAR8           *SlotStr;

    if (EFI_ERROR (gBS->HandleProtocol (Handles[I], &gEfiBlockIoProtocolGuid, (VOID **)&BlkIo)) ||
        BlkIo == NULL || BlkIo->Media == NULL || !BlkIo->Media->MediaPresent ||
        BlkIo->Media->LogicalPartition || BlkIo->Media->BlockSize != UKE_GPT_SECTOR_SIZE ||
        BlkIo->Media->LastBlock < 32ULL) {
      continue;
    }

    if (EFI_ERROR (BlkIo->ReadBlocks (BlkIo, BlkIo->Media->MediaId, 1ULL, UKE_GPT_SECTOR_SIZE, PrimHdr))) {
      continue;
    }
    if (!UkeValidateGptPrimary (PrimHdr, NULL, &Hsz, &Npe, &AltLba, &Pelba)) {
      continue;
    }

    EntryBlocks = (((UINT64)Npe * UKE_GPT_ENTRY_SIZE) + (UKE_GPT_SECTOR_SIZE - 1ULL)) / UKE_GPT_SECTOR_SIZE;
    EntryBytes  = (UINTN)(EntryBlocks * UKE_GPT_SECTOR_SIZE);
    if (Pelba < 2ULL || Pelba + EntryBlocks > BlkIo->Media->LastBlock || EntryBytes > EntriesBufSz) {
      continue;
    }
    if (EFI_ERROR (BlkIo->ReadBlocks (BlkIo, BlkIo->Media->MediaId, Pelba, EntryBytes, Entries))) {
      continue;
    }
    if (!UkeValidateGptPrimary (PrimHdr, Entries, &Hsz, &Npe, &AltLba, &Pelba)) {
      continue;
    }
    if (!UkeFindBootAbEntries (Entries, Npe, &BootA, &BootB)) {
      continue;
    }

    FoundBootLun = TRUE;
    ActiveSlot   = UkeDetectActiveSlot (BootA.Attributes, BootB.Attributes);
    if (ActiveSlot != UkeSlotA && ActiveSlot != UkeSlotB) {
      AsciiSPrint (Msg, sizeof (Msg), "slot=? kind=unknown action=skip attrA=0x%016lx attrB=0x%016lx",
                   BootA.Attributes, BootB.Attributes);
      PublishSlotGuardStatus (Msg);
      break;
    }

    ActiveBoot = (ActiveSlot == UkeSlotA) ? BootA : BootB;
    SlotStr    = (ActiveSlot == UkeSlotA) ? "a" : "b";

    if (ActiveBoot.StartLba > 0ULL && ActiveBoot.StartLba <= BlkIo->Media->LastBlock &&
        !EFI_ERROR (BlkIo->ReadBlocks (BlkIo, BlkIo->Media->MediaId, ActiveBoot.StartLba, UKE_GPT_SECTOR_SIZE, BootHdrBuf))) {
      ActiveKind = UkeClassifyBootHeader (BootHdrBuf);
    }

    if (!UkeShouldRefreshActiveSlot (ActiveSlot, ActiveBoot.Attributes, ActiveKind)) {
      AsciiSPrint (Msg, sizeof (Msg), "slot=%a kind=%a action=%a attr=0x%016lx",
                   SlotStr,
                   BootKindToStr (ActiveKind),
                   (ActiveKind == UkeBootImgUefi) ? "clean" : "skip",
                   ActiveBoot.Attributes);
      PublishSlotGuardStatus (Msg);
      break;
    }

    if (AltLba <= Pelba + EntryBlocks || AltLba > BlkIo->Media->LastBlock ||
        EFI_ERROR (BlkIo->ReadBlocks (BlkIo, BlkIo->Media->MediaId, AltLba, UKE_GPT_SECTOR_SIZE, BakHdr)) ||
        !UkeValidateGptBackup (PrimHdr, BakHdr, AltLba, Pelba, EntryBlocks, Npe, &BakPelba)) {
      AsciiSPrint (Msg, sizeof (Msg), "slot=%a kind=uefi action=abort_bak_invalid attr=0x%016lx",
                   SlotStr, ActiveBoot.Attributes);
      PublishSlotGuardStatus (Msg);
      break;
    }

    UINT64 BeforeAttr = ActiveBoot.Attributes;
    UINT64 AfterAttr  = ActiveBoot.Attributes;
    if (!UkeRefreshActiveBootEntryInPlace (PrimHdr, Entries, Npe, BakHdr, ActiveSlot, &BeforeAttr, &AfterAttr)) {
      AsciiSPrint (Msg, sizeof (Msg), "slot=%a kind=uefi action=clean attr=0x%016lx",
                   SlotStr, ActiveBoot.Attributes);
      PublishSlotGuardStatus (Msg);
      break;
    }

    EFI_STATUS St1 = BlkIo->WriteBlocks (BlkIo, BlkIo->Media->MediaId, BakPelba, EntryBytes, Entries);
    EFI_STATUS St2 = BlkIo->WriteBlocks (BlkIo, BlkIo->Media->MediaId, AltLba, UKE_GPT_SECTOR_SIZE, BakHdr);
    (VOID)BlkIo->FlushBlocks (BlkIo);

    EFI_STATUS St3 = EFI_ABORTED;
    EFI_STATUS St4 = EFI_ABORTED;
    if (!EFI_ERROR (St1) && !EFI_ERROR (St2)) {
      St3 = BlkIo->WriteBlocks (BlkIo, BlkIo->Media->MediaId, Pelba, EntryBytes, Entries);
      St4 = BlkIo->WriteBlocks (BlkIo, BlkIo->Media->MediaId, 1ULL, UKE_GPT_SECTOR_SIZE, PrimHdr);
      (VOID)BlkIo->FlushBlocks (BlkIo);
    }

    AsciiSPrint (Msg, sizeof (Msg),
                 "slot=%a kind=uefi action=refreshed before=0x%016lx after=0x%016lx w=%x/%x/%x/%x",
                 SlotStr, BeforeAttr, AfterAttr,
                 StatusToCompactHex (St1),
                 StatusToCompactHex (St2),
                 StatusToCompactHex (St3),
                 StatusToCompactHex (St4));
    PublishSlotGuardStatus (Msg);
    break;
  }

  if (!FoundBootLun) {
    PublishSlotGuardStatus ("action=no_boot_lun");
  }

Done:
  if (PrimHdr != NULL)    { FreePool (PrimHdr); }
  if (BakHdr != NULL)     { FreePool (BakHdr); }
  if (BootHdrBuf != NULL) { FreePool (BootHdrBuf); }
  if (Entries != NULL)    { FreePool (Entries); }
  FreePool (Handles);
}

EFI_STATUS
EFIAPI
UkeSlotGuardEntryPoint (
  IN EFI_HANDLE       ImageHandle,
  IN EFI_SYSTEM_TABLE *SystemTable
  )
{
  (VOID)ImageHandle;
  (VOID)SystemTable;

  (VOID)gBS->CreateEventEx (
               EVT_NOTIFY_SIGNAL,
               TPL_CALLBACK,
               OnReadyToBoot,
               NULL,
               &gEfiEventReadyToBootGuid,
               &mReadyToBootEvent
               );

  return EFI_SUCCESS;
}
