// SPDX-License-Identifier: BSD-2-Clause-Patent
#include <Library/PlatformSecLib.h>
#include <Library/ArmSmmuDetachLib.h>
#include "../MemoryMapLib/UkeMemoryMap.h"
extern UINT64 gSecEntryArg0;
VOID PlatformInitialize (VOID)
{
  UkePrepareMemoryMap ((CONST VOID *)(UINTN)gSecEntryArg0);
  CONST UINT16 MdpStreams[] = {0x1C00, 0x1C01, 0x1C04, 0x1C06};
  ArmSmmuDetach (MdpStreams, ARRAY_SIZE (MdpStreams));
}
