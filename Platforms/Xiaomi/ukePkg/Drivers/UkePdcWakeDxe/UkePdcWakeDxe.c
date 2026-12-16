// SPDX-License-Identifier: BSD-2-Clause-Patent
/** @file
  Arm the Xiaomi Pad 7 (SM7675 / uke) lid wake route at ReadyToBoot.

  PDC 3.2 enables each IRQ in its own configuration register. Only access
  the version and pin 125 here. Probing other pins can raise an XPU SError.
**/

#include <Uefi.h>
#include <Guid/EventGroup.h>
#include <Library/BaseLib.h>
#include <Library/DebugLib.h>
#include <Library/IoLib.h>
#include <Library/PrintLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/UefiDriverEntryPoint.h>
#include <Library/UefiRuntimeServicesTableLib.h>

#define PDC_VERSION_REG        0x0B221000U
#define PDC_VERSION_MASK       0x00FFFF00U
#define PDC_VERSION_3_2        0x00030200U
#define PDC_IRQ_125_CFG        0x0B220304U
#define PDC_EDGE_DUAL          0x7U
#define PDC_IRQ_ENABLE         BIT3
#define PDC_IRQ_CFG_MASK       0xFU
#define PDC_LID_CFG            (PDC_EDGE_DUAL | PDC_IRQ_ENABLE)

#define TLMM_GPIO99_INTR_CFG   0x0F163008U
#define TLMM_WAKEUP_PRESENT    BIT6
#define TLMM_WAKEUP_ENABLE     BIT7

STATIC EFI_GUID mUkePdcWakeVarGuid = {
  0xCB5F6707, 0x546A, 0x46E3, { 0xBF, 0x1D, 0xA0, 0xF3, 0xC5, 0xD0, 0x02, 0xEF }
};

STATIC BOOLEAN mPdcWakeRan = FALSE;

STATIC
VOID
PublishPdcWakeStatus (
  IN CONST CHAR8 *Msg
  )
{
  EFI_STATUS Status;

  DEBUG ((DEBUG_ERROR, "[UKE-PDC-WAKE] %a\n", Msg));
  Status = gRT->SetVariable (
                  L"UkePdcWake",
                  &mUkePdcWakeVarGuid,
                  EFI_VARIABLE_BOOTSERVICE_ACCESS | EFI_VARIABLE_RUNTIME_ACCESS,
                  AsciiStrLen (Msg),
                  (VOID *)Msg
                  );
  if (EFI_ERROR (Status)) {
    DEBUG ((DEBUG_ERROR, "[UKE-PDC-WAKE] SetVariable failed: %r\n", Status));
  }
}

STATIC
VOID
EFIAPI
OnReadyToBoot (
  IN EFI_EVENT Event,
  IN VOID      *Context
  )
{
  UINT32      Version;
  // MAX_UINT32 marks registers left unread when a prerequisite failed.
  UINT32      GpioBefore = MAX_UINT32;
  UINT32      GpioAfter  = MAX_UINT32;
  UINT32      PdcBefore  = MAX_UINT32;
  UINT32      PdcAfter   = MAX_UINT32;
  CONST CHAR8 *Result;
  CHAR8       Msg[192];

  (VOID)Context;

  if (mPdcWakeRan) {
    return;
  }
  mPdcWakeRan = TRUE;
  gBS->CloseEvent (Event);

  Version = MmioRead32 (PDC_VERSION_REG);
  if ((Version & PDC_VERSION_MASK) < PDC_VERSION_3_2) {
    Result = "skip reason=version";
    goto Publish;
  }

  GpioBefore = MmioRead32 (TLMM_GPIO99_INTR_CFG);
  GpioAfter  = GpioBefore;
  if ((GpioBefore & TLMM_WAKEUP_PRESENT) == 0U) {
    Result = "skip reason=no_wakeup";
    goto Publish;
  }

  // Preserve TARGET_PROC and local TLMM interrupt delivery.
  if ((GpioBefore & TLMM_WAKEUP_ENABLE) == 0U) {
    MmioWrite32 (TLMM_GPIO99_INTR_CFG, GpioBefore | TLMM_WAKEUP_ENABLE);
    GpioAfter = MmioRead32 (TLMM_GPIO99_INTR_CFG);
    if (GpioAfter != (GpioBefore | TLMM_WAKEUP_ENABLE)) {
      Result = "skip reason=tlmm_readback";
      goto Publish;
    }
  }

  // Both lid transitions produce rising pulses on GIC SPI 0x03F (GSIV 0x05F).
  PdcBefore = MmioRead32 (PDC_IRQ_125_CFG);
  MmioWrite32 (PDC_IRQ_125_CFG, (PdcBefore & ~PDC_IRQ_CFG_MASK) | PDC_LID_CFG);
  PdcAfter = MmioRead32 (PDC_IRQ_125_CFG);
  Result   = ((PdcAfter & PDC_IRQ_CFG_MASK) == PDC_LID_CFG) ? "ok" : "skip reason=pdc_readback";

Publish:
  AsciiSPrint (Msg, sizeof (Msg),
               "ver=0x%08x g99cfg_before=0x%08x g99cfg_after=0x%08x "
               "pdc125_before=0x%08x pdc125_after=0x%08x status=%a",
               Version, GpioBefore, GpioAfter, PdcBefore, PdcAfter, Result);
  PublishPdcWakeStatus (Msg);
}

EFI_STATUS
EFIAPI
UkePdcWakeEntryPoint (
  IN EFI_HANDLE       ImageHandle,
  IN EFI_SYSTEM_TABLE *SystemTable
  )
{
  EFI_EVENT ReadyToBootEvent;

  (VOID)ImageHandle;
  (VOID)SystemTable;

  return gBS->CreateEventEx (
                EVT_NOTIFY_SIGNAL,
                TPL_CALLBACK,
                OnReadyToBoot,
                NULL,
                &gEfiEventReadyToBootGuid,
                &ReadyToBootEvent
                );
}
