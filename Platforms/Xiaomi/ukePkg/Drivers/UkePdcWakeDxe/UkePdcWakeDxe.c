// SPDX-License-Identifier: BSD-2-Clause-Patent
/** @file
  Arm the Xiaomi Pad 7 (SM7675 / uke) lid and Pogo keyboard wake routes at ReadyToBoot.

  PDC 3.2 enables each IRQ in its own configuration register. Only access
  the version and pins 125 and 145. Probing other pins can raise an XPU SError.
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
#define PDC_IRQ_145_CFG        0x0B220354U
#define PDC_EDGE_RISING        0x6U
#define PDC_EDGE_DUAL          0x7U
#define PDC_IRQ_ENABLE         BIT3
#define PDC_IRQ_CFG_MASK       0xFU

#define TLMM_GPIO99_INTR_CFG   0x0F163008U
#define TLMM_GPIO116_INTR_CFG  0x0F174008U
#define TLMM_WAKEUP_PRESENT    BIT6
#define TLMM_WAKEUP_ENABLE     BIT7

typedef struct {
  CHAR8  Name[4];
  UINT32 Gpio;
  UINT32 Pdc;
  UINT32 Edge;
  UINTN  GpioReg;
  UINTN  PdcReg;
} PDC_WAKE_ROUTE;

typedef struct {
  UINT32 GpioBefore;
  UINT32 GpioAfter;
  UINT32 PdcBefore;
  UINT32 PdcAfter;
} PDC_WAKE_READBACK;

STATIC CONST PDC_WAKE_ROUTE mWakeRoutes[] = {
  { "lid", 99,  125, PDC_EDGE_DUAL,   TLMM_GPIO99_INTR_CFG,  PDC_IRQ_125_CFG },
  { "kbd", 116, 145, PDC_EDGE_RISING, TLMM_GPIO116_INTR_CFG, PDC_IRQ_145_CFG }
};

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
CONST CHAR8 *
ArmPdcWakeRoute (
  IN     CONST PDC_WAKE_ROUTE *Route,
  IN OUT PDC_WAKE_READBACK    *State
  )
{
  UINT32 Expected;

  State->GpioBefore = MmioRead32 (Route->GpioReg);
  State->GpioAfter  = State->GpioBefore;
  if ((State->GpioBefore & TLMM_WAKEUP_PRESENT) == 0U) {
    return "skip_no_wakeup";
  }

  // Preserve TARGET_PROC and local TLMM interrupt delivery.
  if ((State->GpioBefore & TLMM_WAKEUP_ENABLE) == 0U) {
    Expected = State->GpioBefore | TLMM_WAKEUP_ENABLE;
    MmioWrite32 (Route->GpioReg, Expected);
    State->GpioAfter = MmioRead32 (Route->GpioReg);
    if (State->GpioAfter != Expected) {
      return "tlmm_readback_failed";
    }
  }

  State->PdcBefore = MmioRead32 (Route->PdcReg);
  Expected         = (State->PdcBefore & ~PDC_IRQ_CFG_MASK) | Route->Edge | PDC_IRQ_ENABLE;
  MmioWrite32 (Route->PdcReg, Expected);
  State->PdcAfter = MmioRead32 (Route->PdcReg);
  return (State->PdcAfter == Expected) ? "ok" : "pdc_readback_failed";
}

STATIC
VOID
EFIAPI
OnReadyToBoot (
  IN EFI_EVENT Event,
  IN VOID      *Context
  )
{
  UINT32 Version;
  UINTN  Index;
  UINTN  Length;
  CHAR8  Msg[320];

  (VOID)Context;

  if (mPdcWakeRan) {
    return;
  }
  mPdcWakeRan = TRUE;
  gBS->CloseEvent (Event);

  Version = MmioRead32 (PDC_VERSION_REG);
  Length  = AsciiSPrint (Msg, sizeof (Msg), "ver=0x%08x", Version);
  for (Index = 0; Index < ARRAY_SIZE (mWakeRoutes); Index++) {
    // MAX_UINT32 marks registers left unread when a prerequisite failed.
    PDC_WAKE_READBACK    State  = { MAX_UINT32, MAX_UINT32, MAX_UINT32, MAX_UINT32 };
    CONST PDC_WAKE_ROUTE *Route = &mWakeRoutes[Index];
    CONST CHAR8          *Result;

    Result = ((Version & PDC_VERSION_MASK) < PDC_VERSION_3_2) ?
             "skip_version" : ArmPdcWakeRoute (Route, &State);
    Length += AsciiSPrint (
                Msg + Length, sizeof (Msg) - Length,
                " g%ucfg_before=0x%08x g%ucfg_after=0x%08x"
                " pdc%u_before=0x%08x pdc%u_after=0x%08x %a_status=%a",
                Route->Gpio, State.GpioBefore, Route->Gpio, State.GpioAfter,
                Route->Pdc, State.PdcBefore, Route->Pdc, State.PdcAfter,
                Route->Name, Result
                );
  }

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
