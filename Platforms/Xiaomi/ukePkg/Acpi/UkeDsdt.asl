// SPDX-License-Identifier: BSD-2-Clause-Patent
// Xiaomi Pad 7 (SM7675). The MADT and PPTT use processor UIDs 0 through 7.
#ifndef UKE_LPI_STAGE
#define UKE_LPI_STAGE 1
#endif

#if UKE_LPI_STAGE >= 2
#define CORE_STATES 3
#else
#if UKE_LPI_STAGE == 1
#define CORE_STATES 2
#else
#define CORE_STATES 1
#endif
#endif

#if UKE_LPI_STAGE == 4
#define PARENT_STATES 3
#else
#if UKE_LPI_STAGE == 3
#define PARENT_STATES 1
#else
#define PARENT_STATES 0
#endif
#endif

DefinitionBlock ("UkeDsdt.aml", "DSDT", 2, "UKEWOA", "SM7675", 1)
{
    Scope (\_SB)
    {
        // ACPI 6.4 6.2.11.2. Query and commit have the same stateless
        // response. Never set a capability the caller did not request.
        Method (_OSC, 4, Serialized)
        {
            If (SizeOf (Arg3) < 4)
            {
                Return (Buffer (4) { 0x02, 0, 0, 0 })
            }

            CreateDWordField (Arg3, Zero, STAT)
            If (Arg0 != ToUUID ("0811B06E-4A27-44F9-8D60-3CBBC22E7B48"))
            {
                STAT = 0x04  // Unknown UUID, preserve capabilities
                Return (Arg3)
            }
            If ((Arg2 < 2) || (SizeOf (Arg3) < 8))
            {
                STAT = 0x02  // Malformed platform capabilities buffer
                Return (Arg3)
            }

            STAT = Zero
            If (Arg1 != One)
            {
                STAT = 0x08  // Only revision 1 is understood
            }

            // DWORD 2: CPPC (5), CPPC2 (6), platform-coordinated LPI (7)
            // and flexible CPPC register spaces (14, EPSS + AMU).
            // Do not grant OS-initiated mode (8) or require it for _LPI.
            CreateDWordField (Arg3, 4, CAPS)
            Local0 = CAPS & 0x000040E0
            If (Local0 != CAPS)
            {
                STAT |= 0x10
                CAPS = Local0
            }
            Return (Arg3)
        }

        // ACPI 6.4 8.4.4.3, Arm DEN0048C 3.1. Core context loss (bit 0)
        // includes the local generic timer. Bit 1 is external trace loss.
        // Only rail-pc can enable parent states. Timings in microseconds
        // are minimum residency and conservative entry + exit latency.
        // All nested Packages and ResourceTemplates must expand inline in AML:
        // Windows fxppm.sys AcpiParseLpiObject rejects unresolved NameString
        // references inside static Package() objects.
#define UKE_NCTR ResourceTemplate () { Register (SystemMemory, 0, 0, 0, 0) }
#define UKE_CWFI Package () \
        { \
            One, One, One, Zero, Zero, Zero, \
            ResourceTemplate () { Register (FFixedHW, 32, 0, 0xFFFFFFFF, 3) }, \
            UKE_NCTR, UKE_NCTR, "WFI" \
        }
#define UKE_PC03 ResourceTemplate () { Register (FFixedHW, 32, 0, 0x40000003, 3) }
#define UKE_PC04 ResourceTemplate () { Register (FFixedHW, 32, 0, 0x40000004, 3) }

        Name (SLPI, Package ()
        {
            Zero, Zero, CORE_STATES, UKE_CWFI,
#if UKE_LPI_STAGE >= 1
            Package () { 3200, 1150, One, One, Zero, Zero, UKE_PC03, UKE_NCTR, UKE_NCTR, "pc" },
#endif
#if UKE_LPI_STAGE >= 2
            Package () { 6700, 1300, One, One, Zero, PARENT_STATES, UKE_PC04, UKE_NCTR, UKE_NCTR, "rail-pc" }
#endif
        })
        Name (GLPI, Package ()
        {
            Zero, Zero, CORE_STATES, UKE_CWFI,
#if UKE_LPI_STAGE >= 1
            Package () { 4011, 1500, One, One, Zero, Zero, UKE_PC03, UKE_NCTR, UKE_NCTR, "pc" },
#endif
#if UKE_LPI_STAGE >= 2
            Package () { 7951, 1600, One, One, Zero, PARENT_STATES, UKE_PC04, UKE_NCTR, UKE_NCTR, "rail-pc" }
#endif
        })
        Name (PLPI, Package ()
        {
            Zero, Zero, CORE_STATES, UKE_CWFI,
#if UKE_LPI_STAGE >= 1
            Package () { 6230, 1650, One, One, Zero, Zero, UKE_PC03, UKE_NCTR, UKE_NCTR, "pc" },
#endif
#if UKE_LPI_STAGE >= 2
            Package () { 7480, 1850, One, One, Zero, PARENT_STATES, UKE_PC04, UKE_NCTR, UKE_NCTR, "rail-pc" }
#endif
        })

        // Preserve the deployed PEP's flat BIOS paths until CLUSTER_PD
        // is actually exposed. Its eight children share one power domain.
#if UKE_LPI_STAGE >= 3
        Device (CLUS)
        {
            Name (_HID, "ACPI0010")
            Name (_UID, 0x10)

            // Platform coordination requires LevelID 0. Register entry
            // methods replace the child command with the complete DTB
            // power_state. Integer methods would add it to 0x40000004.
            Name (_LPI, Package ()
            {
                Zero, Zero, PARENT_STATES,
                Package ()
                {
                    9144, 3100, One, One, Zero, Zero,
                    ResourceTemplate () { Register (FFixedHW, 32, 0, 0x41000044, 3) },
                    UKE_NCTR, UKE_NCTR, "l3-off"
                },
#if UKE_LPI_STAGE == 4
                Package ()
                {
                    8550, 4362, One, One, Zero, Zero,
                    ResourceTemplate () { Register (FFixedHW, 32, 0, 0x41001344, 3) },
                    UKE_NCTR, UKE_NCTR, "cx-ret"
                },
                Package ()
                {
                    10150, 7200, One, One, Zero, Zero,
                    ResourceTemplate () { Register (FFixedHW, 32, 0, 0x4100B344, 3) },
                    UKE_NCTR, UKE_NCTR, "llcc-off"
                }
#endif
            })
#endif

            Device (CPU0)
            {
                Name (_HID, "ACPI0007")
                Name (_UID, 0)
                Name (_STA, 0x0F)
                Method (_LPI, 0, NotSerialized) { Return (\_SB.SLPI) }
            }

            Device (CPU1)
            {
                Name (_HID, "ACPI0007")
                Name (_UID, 1)
                Name (_STA, 0x0F)
                Method (_LPI, 0, NotSerialized) { Return (\_SB.SLPI) }
            }

            Device (CPU2)
            {
                Name (_HID, "ACPI0007")
                Name (_UID, 2)
                Name (_STA, 0x0F)
                Method (_LPI, 0, NotSerialized) { Return (\_SB.SLPI) }
            }

            Device (CPU3)
            {
                Name (_HID, "ACPI0007")
                Name (_UID, 3)
                Name (_STA, 0x0F)
                Method (_LPI, 0, NotSerialized) { Return (\_SB.GLPI) }
            }

            Device (CPU4)
            {
                Name (_HID, "ACPI0007")
                Name (_UID, 4)
                Name (_STA, 0x0F)
                Method (_LPI, 0, NotSerialized) { Return (\_SB.GLPI) }
            }

            Device (CPU5)
            {
                Name (_HID, "ACPI0007")
                Name (_UID, 5)
                Name (_STA, 0x0F)
                Method (_LPI, 0, NotSerialized) { Return (\_SB.GLPI) }
            }

            Device (CPU6)
            {
                Name (_HID, "ACPI0007")
                Name (_UID, 6)
                Name (_STA, 0x0F)
                Method (_LPI, 0, NotSerialized) { Return (\_SB.GLPI) }
            }

            Device (CPU7)
            {
                Name (_HID, "ACPI0007")
                Name (_UID, 7)
                Name (_STA, 0x0F)
                Method (_LPI, 0, NotSerialized) { Return (\_SB.PLPI) }
            }
#if UKE_LPI_STAGE >= 3
        }
#endif
    }
}
