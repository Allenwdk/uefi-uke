// SPDX-License-Identifier: BSD-2-Clause-Patent
// Standalone sensor enumeration for rev57, which has no ACPI ADSP device.
// Use with the original rev57 UKEPERI table. Newer UKEPERI tables already define SNS0.
DefinitionBlock ("UkeSensorHubRev57.aml", "SSDT", 2, "XIAOMI", "UKESNS", 1)
{
    Scope (\_SB)
    {
        Device (SNS0)
        {
            Name (_HID, "UKES0005")
            Name (_UID, Zero)

            Method (_STA, 0, NotSerialized)
            {
                Return (0x0F)
            }
        }
    }
}
