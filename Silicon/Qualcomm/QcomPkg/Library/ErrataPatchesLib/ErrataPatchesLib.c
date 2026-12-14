/**
  Copyright (c) 2022-2023 DuoWoA authors
  SPDX-License-Identifier: MIT
**/

#include <Library/DebugLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/CacheMaintenanceLib.h>
#include <Library/ErrataPatchesLib.h>

#include "ShellCode.h"

#define IN_RANGE(x, a, b) ((x) >= (a) && (x) <= (b))
#define GET_BITS(x)       (IN_RANGE (((x) & (~0x20)), 'A', 'F') ? (((x) & (~0x20)) - 'A' + 0xA) : (IN_RANGE ((x), '0', '9') ? ((x) - '0') : 0))
#define GET_BYTE(a, b)    ((UINT8)((GET_BITS (a) << 4) | GET_BITS (b)))

STATIC
BOOLEAN
IsHexDigitChar (
  IN CHAR8  Ch
  )
{
  return IN_RANGE (Ch, '0', '9') || IN_RANGE ((Ch & (~0x20)), 'A', 'F');
}

EFI_PHYSICAL_ADDRESS
FindPattern (
  IN EFI_PHYSICAL_ADDRESS  Base,
  IN UINTN                 Length,
  IN CONST CHAR8          *Pattern)
{
  EFI_PHYSICAL_ADDRESS  FirstMatch;
  CONST CHAR8          *PatternStart;
  CONST CHAR8          *CurrentPattern;
  EFI_PHYSICAL_ADDRESS  End;

  if (Base == 0 || Length == 0 || Pattern == NULL || Length > MAX_UINT64 - Base) {
    return 0;
  }

  PatternStart = Pattern;
  while (*PatternStart == ' ') {
    PatternStart++;
  }

  if (*PatternStart == '\0') {
    return 0;
  }

  FirstMatch     = 0;
  CurrentPattern = PatternStart;
  End            = Base + Length;

  for (EFI_PHYSICAL_ADDRESS Current = Base; Current < End; Current++) {
    CHAR8    CharByte;
    BOOLEAN  Wildcard;
    BOOLEAN  Matched;
    UINTN    TokenLen;

    while (*CurrentPattern == ' ') {
      CurrentPattern++;
    }

    CharByte = CurrentPattern[0];
    if (CharByte == '\0') {
      return FirstMatch;
    }

    Wildcard = (CharByte == '?');
    if (Wildcard) {
      TokenLen = (CurrentPattern[1] == '?') ? 2 : 1;
      Matched  = TRUE;
    } else {
      if (!IsHexDigitChar (CharByte) || !IsHexDigitChar (CurrentPattern[1])) {
        return 0;
      }
      TokenLen = 2;
      Matched  = (*(CONST UINT8 *)(UINTN)Current == GET_BYTE (CharByte, CurrentPattern[1]));
    }

    if (Matched) {
      if (FirstMatch == 0) {
        FirstMatch = Current;
      }

      CurrentPattern += TokenLen;
      while (*CurrentPattern == ' ') {
        CurrentPattern++;
      }

      if (*CurrentPattern == '\0') {
        return FirstMatch;
      }
    } else {
      if (FirstMatch != 0) {
        // Rewind to FirstMatch so the loop's Current++ resumes at FirstMatch + 1.
        Current    = FirstMatch;
        FirstMatch = 0;
      }
      CurrentPattern = PatternStart;
    }
  }

  return 0;
}

#if HAS_ACTLR_EL1_UNIMPLEMENTED_ERRATA == 1
VOID
ApplyReadActrlEl1Patch (
  IN EFI_PHYSICAL_ADDRESS Base,
  IN UINTN                Length)
{
  CONST UINT8           FixedInstruction[] = {0x08, 0x00, 0x80, 0xD2};
  EFI_PHYSICAL_ADDRESS  Cursor;
  EFI_PHYSICAL_ADDRESS  End;
  UINTN                 PatchCount;

  if (Base == 0 || Length < sizeof (FixedInstruction) || Length > MAX_UINT64 - Base) {
    return;
  }

  Cursor     = Base;
  End        = Base + Length;
  PatchCount = 0;

  while (Cursor <= End - sizeof (FixedInstruction)) {
    EFI_PHYSICAL_ADDRESS  IllegalInstruction;

    IllegalInstruction = FindPattern (Cursor, (UINTN)(End - Cursor), "28 10 38 D5");
    if (IllegalInstruction == 0 || IllegalInstruction > End - sizeof (FixedInstruction)) {
      break;
    }

    if ((IllegalInstruction & 3) != 0) {
      Cursor = IllegalInstruction + 1;
      continue;
    }

    // Replace Faulty Instruction (MRS x8, ACTLR_EL1 -> MOV x8, #0)
    CopyMem ((VOID *)(UINTN)IllegalInstruction, (CONST VOID *)FixedInstruction, sizeof (FixedInstruction));

    // Synchronize D-cache and I-cache for the patched instruction
    WriteBackDataCacheRange         ((VOID *)(UINTN)IllegalInstruction, sizeof (FixedInstruction));
    InvalidateInstructionCacheRange ((VOID *)(UINTN)IllegalInstruction, sizeof (FixedInstruction));

    PatchCount++;
    Cursor = IllegalInstruction + sizeof (FixedInstruction);
  }

  if (PatchCount == 0) {
    DEBUG ((EFI_D_WARN, "%a: No ACTLR_EL1 Read Instruction was Found\n", __FUNCTION__));
  } else {
    DEBUG ((EFI_D_INFO, "%a: Patched %u ACTLR_EL1 Read Instruction(s)\n", __FUNCTION__, (UINT32)PatchCount));
  }
}
#endif

EFI_STATUS
ApplyPlatformErrataPatches (
  IN EFI_PHYSICAL_ADDRESS Base,
  IN UINTN                Length)
{
#if HAS_ACTLR_EL1_UNIMPLEMENTED_ERRATA == 1
  // Apply ACTRL_EL1 Errata Patch
  ApplyReadActrlEl1Patch (Base, Length);
#endif

  return EFI_SUCCESS;
}

VOID
GetPlatformTransferToKernelShellCode (
  OUT UINT8 **ShellCode,
  OUT UINTN  *ShellCodeSize)
{
  // Pass Shell Code Data
  *ShellCode     = TransferToKernelShellCode;
  *ShellCodeSize = sizeof (TransferToKernelShellCode);
}
