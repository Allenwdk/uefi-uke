/** @file
  Runtime reset support for Xiaomi Pad 7.

  SPDX-License-Identifier: BSD-2-Clause-Patent
**/

#include <Uefi.h>

#include <IndustryStandard/ArmStdSmc.h>
#include <Library/ArmMonitorLib.h>
#include <Library/ResetSystemLib.h>

STATIC
VOID
UkePsciCall (
  IN UINTN  Function
  )
{
  ARM_MONITOR_ARGS  Args = { Function };

  ArmMonitorCall (&Args);
}

VOID
EFIAPI
ResetCold (
  VOID
  )
{
  UkePsciCall (ARM_SMC_ID_PSCI_SYSTEM_RESET);
}

VOID
EFIAPI
ResetWarm (
  VOID
  )
{
  // The stock Palawan reset driver uses SYSTEM_RESET for normal restarts.
  ResetCold ();
}

VOID
EFIAPI
ResetShutdown (
  VOID
  )
{
  UkePsciCall (ARM_SMC_ID_PSCI_SYSTEM_OFF);
}

VOID
EFIAPI
ResetPlatformSpecific (
  IN UINTN  DataSize,
  IN VOID   *ResetData
  )
{
  ResetCold ();
}

VOID
EFIAPI
ResetSystem (
  IN EFI_RESET_TYPE  ResetType,
  IN EFI_STATUS      ResetStatus,
  IN UINTN           DataSize,
  IN VOID            *ResetData OPTIONAL
  )
{
  switch (ResetType) {
    case EfiResetCold:
      ResetCold ();
      break;
    case EfiResetWarm:
      ResetWarm ();
      break;
    case EfiResetShutdown:
      ResetShutdown ();
      break;
    case EfiResetPlatformSpecific:
      ResetPlatformSpecific (DataSize, ResetData);
      break;
    default:
      break;
  }
}
