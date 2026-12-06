// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// UkeSsdtEmpty.asl
// Replacement empty SSDT for Silicium-ACPI/Common/SSDT.aml.
// Eliminates the empty \_SB.SSDE device that currently causes PnP Code 28 in WinPE.
//
DefinitionBlock ("SSDT.aml", "SSDT", 2, "XIAOMI", "UKENULL", 1)
{
}
