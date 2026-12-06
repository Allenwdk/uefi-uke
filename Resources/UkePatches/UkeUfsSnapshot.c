// SPDX-License-Identifier: BSD-2-Clause-Patent
// Read-only standard UFSHCI registers, saved only to the tagged diagnostic volume.
// Register offsets: Linux v6.12 include/ufs/ufshci.h (standard UFSHCI interface).
#include "UkeUfsSnapshot.h"
#include <Guid/FileInfo.h>
#include <Library/BaseLib.h>
#include <Library/DebugLib.h>
#include <Library/IoLib.h>
#include <Library/PrintLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Protocol/SimpleFileSystem.h>

#define UKE_UFS_MMIO  0x01D84000U
STATIC BOOLEAN mUkeSnapshotSaved = FALSE;

EFI_STATUS
UkeSavePrebootUfsSnapshot (IN EFI_HANDLE Volume)
{
  STATIC CONST CHAR8 Expected[] =
    "UKE_DIAGNOSTIC_VOLUME_e8c12a12_f3589a5d-b2cd-4759-b239-f353f2e26c0c";
  STATIC CONST struct { UINT32 Offset; CONST CHAR8 *Name; } Registers[] = {
    {0x00, "CAP"}, {0x08, "VER"}, {0x30, "HCS"}, {0x34, "HCE"},
    {0x20, "IS"}, {0x24, "IE"}, {0x38, "UECPA"}, {0x3C, "UECDL"},
    {0x40, "UECN"}, {0x44, "UECT"}, {0x48, "UECDME"},
    {0x50, "UTRLBA"}, {0x54, "UTRLBAU"}, {0x58, "UTRLDBR"}, {0x60, "UTRLRUN"},
    {0x70, "UTMRLBA"}, {0x74, "UTMRLBAU"}, {0x78, "UTMRLDBR"}, {0x80, "UTMRLRUN"},
    {0x90, "UICCMD"}, {0x94, "UICARG1"}, {0x98, "UICARG2"}, {0x9C, "UICARG3"}
  };
  EFI_SIMPLE_FILE_SYSTEM_PROTOCOL *Fs = NULL;
  EFI_FILE_PROTOCOL *Root = NULL, *Marker = NULL, *Log = NULL;
  EFI_STATUS Status;
  CHAR8 Tag[128] = {0};
  CHAR8 Text[4096];
  UINT64 InfoWords[64];
  UINT32 Values[ARRAY_SIZE (Registers)];
  UINTN Size, Used, Index;

  if (mUkeSnapshotSaved) {
    return EFI_ALREADY_STARTED;
  }
  Status = gBS->HandleProtocol (Volume, &gEfiSimpleFileSystemProtocolGuid, (VOID **)&Fs);
  if (EFI_ERROR (Status)) {
    return Status;
  }
  Status = Fs->OpenVolume (Fs, &Root);
  if (EFI_ERROR (Status)) {
    return Status;
  }
  Status = Root->Open (Root, &Marker, L"\\UKE_WINPE_MEDIA.TAG", EFI_FILE_MODE_READ, 0);
  if (EFI_ERROR (Status)) {
    goto Done;
  }
  Size = sizeof (Tag) - 1;
  Status = Marker->Read (Marker, &Size, Tag);
  if (EFI_ERROR (Status) || Size >= sizeof (Tag)) {
    goto Done;
  }
  while ((Size > 0) && ((Tag[Size-1] == '\r') || (Tag[Size-1] == '\n') || (Tag[Size-1] == 0))) {
    Size--;
  }
  Tag[Size] = 0;
  if (AsciiStrCmp (Tag, Expected) != 0) {
    Status = EFI_NOT_FOUND;
    goto Done;
  }
  // File creation is permitted only after exact serial/GPT marker validation.
  Status = Root->Open (Root, &Log, L"\\UKE_PREBOOT_UFS_REV39.TXT",
                       EFI_FILE_MODE_READ | EFI_FILE_MODE_WRITE | EFI_FILE_MODE_CREATE, 0);
  if (EFI_ERROR (Status)) {
    goto Done;
  }
  Size = sizeof (InfoWords);
  Status = Log->GetInfo (Log, &gEfiFileInfoGuid, &Size, InfoWords);
  if (EFI_ERROR (Status)) {
    goto Done;
  }
  if (((EFI_FILE_INFO *)InfoWords)->FileSize > 64 * 1024) {
    Status = EFI_VOLUME_FULL;
    goto Done;
  }
  // No HCE/interrupt/doorbell/UIC/clock/PHY writes, no register polling or delays.
  Values[0] = MmioRead32 (UKE_UFS_MMIO + Registers[0].Offset);
  Values[1] = MmioRead32 (UKE_UFS_MMIO + Registers[1].Offset);
  if ((Values[0] == 0) || (Values[0] == MAX_UINT32) ||
      (Values[1] == 0) || (Values[1] == MAX_UINT32)) {
    Status = EFI_DEVICE_ERROR;
    goto Done;
  }
  for (Index = 2; Index < ARRAY_SIZE (Registers); Index++) {
    Values[Index] = MmioRead32 (UKE_UFS_MMIO + Registers[Index].Offset);
  }
  Used = AsciiSPrint (Text, sizeof (Text),
    "\r\nUKE REV39 PREBOOT UFS SNAPSHOT\r\n"
    "phase=before Microsoft boot manager LoadImage, not at ExitBootServices\r\n"
    "mmio=0x01D84000 resource_length=0x3000 irq=297\r\n"
    "scope=standard register reads only; hardware state can change later\r\n");
  for (Index = 0; Index < ARRAY_SIZE (Registers); Index++) {
    Used += AsciiSPrint (Text + Used, sizeof (Text) - Used,
      "offset=0x%03x %-10a value=0x%08x\r\n", Registers[Index].Offset, Registers[Index].Name, Values[Index]);
  }
  Used += AsciiSPrint (Text + Used, sizeof (Text) - Used,
    "HCE_enabled=%u HCS_device_present=%u HCS_transfer_ready=%u HCS_task_ready=%u HCS_uic_ready=%u\r\n",
    Values[3] & 1, Values[2] & 1, (Values[2] >> 1) & 1,
    (Values[2] >> 2) & 1, (Values[2] >> 3) & 1);
  Status = Log->SetPosition (Log, MAX_UINT64);
  if (EFI_ERROR (Status)) {
    goto Done;
  }
  Size = Used;
  Status = Log->Write (Log, &Size, Text);
  if (!EFI_ERROR (Status) && (Size != Used)) {
    Status = EFI_DEVICE_ERROR;
  }
  if (!EFI_ERROR (Status)) {
    Status = Log->Flush (Log);
  }
  if (!EFI_ERROR (Status)) {
    mUkeSnapshotSaved = TRUE;
  }
Done:
  if (Log != NULL) { Log->Close (Log); }
  if (Marker != NULL) { Marker->Close (Marker); }
  if (Root != NULL) { Root->Close (Root); }
  return Status;
}
