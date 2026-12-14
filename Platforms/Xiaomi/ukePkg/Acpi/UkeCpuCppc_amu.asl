// SPDX-License-Identifier: BSD-2-Clause-Patent
DefinitionBlock ("UkeCpuCppc_amu.aml", "SSDT", 2, "UKEWOA", "UKECPU  ", 1)
{
    External (\_SB.CPU0, DeviceObj)
    External (\_SB.CPU1, DeviceObj)
    External (\_SB.CPU2, DeviceObj)
    External (\_SB.CPU3, DeviceObj)
    External (\_SB.CPU4, DeviceObj)
    External (\_SB.CPU5, DeviceObj)
    External (\_SB.CPU6, DeviceObj)
    External (\_SB.CPU7, DeviceObj)

#ifdef UKE_NATIVE_WFI_LPI
    // Lab-only ACPI-native FFH WFI on the eight original ACPI0007 devices.
    // Normal images leave the idle topology to the PEP PPM callbacks.
    Scope (\_SB)
    {
        Name (ULPI, Package ()
        {
            Zero, // Revision
            Zero, // Level ID
            One,  // State count
            Package ()
            {
                One,  // Minimum residency, us
                One,  // Worst-case wake latency, us
                One,  // Enabled
                Zero, // Retain architectural context and local timer
                Zero, // No residency counter
                Zero, // No parent state enabled by this entry
                ResourceTemplate () { Register (FFixedHW, 0x20, 0, 0xFFFFFFFF, 0x03) },
                ResourceTemplate () { Register (SystemMemory, 0, 0, 0) },
                ResourceTemplate () { Register (SystemMemory, 0, 0, 0) },
                "WFI"
            }
        })
    }

#endif

    Scope (\_SB.CPU0)
    {
#ifdef UKE_NATIVE_WFI_LPI
        Method (_LPI, 0, NotSerialized) { Return (\_SB.ULPI) }
#endif

        Name (_PSD, Package (0x01)
        {
            Package (0x05) { 0x05, 0x00, 0x00, 0xFE, 0x03 }
        })
        Name (_CPC, Package (0x17)
        {
            0x17,   // NumEntries = 23
            0x03,   // Revision = 3
            0x0D,   // [2] HighestPerformance
            0x0D,   // [3] NominalPerformance
            0x04,   // [4] LowestNonlinearPerformance
            0x01,   // [5] LowestPerformance
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [6] Guaranteed
            ResourceTemplate () { Register (SystemMemory, 0x06, 0x00, 0x17D91320, 0x03) }, // [7] Desired (EPSS +0x320)
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [8] MinPerf
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [9] MaxPerf
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [10] PerfRedTol
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [11] TimeWindow
            0x00000000, // [12] CounterWraparound
            ResourceTemplate () { Register (FFixedHW, 0x40, 0x00, 0x0000000000000001, 0x04) }, // [13] ReferenceCounter
            ResourceTemplate () { Register (FFixedHW, 0x40, 0x00, 0x0000000000000000, 0x04) }, // [14] DeliveredCounter
            ResourceTemplate () { Register (SystemMemory, 0x01, 0x00, 0x17D91308, 0x03) }, // [15] PerfLimited
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [16] CPPCEnable
            0x00000000, // [17] AutonomousEnable
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [18] AutoActivityWindow
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [19] EPP
            0x0D,   // [20] ReferencePerformance
            0x016D, // [21] LowestFrequency (365 MHz)
            0x076D  // [22] NominalFrequency (1901 MHz)
        })
    }

    Scope (\_SB.CPU1)
    {
#ifdef UKE_NATIVE_WFI_LPI
        Method (_LPI, 0, NotSerialized) { Return (\_SB.ULPI) }
#endif

        Name (_PSD, Package (0x01)
        {
            Package (0x05) { 0x05, 0x00, 0x00, 0xFE, 0x03 }
        })
        Name (_CPC, Package (0x17)
        {
            0x17,   // NumEntries = 23
            0x03,   // Revision = 3
            0x0D,   // [2] HighestPerformance
            0x0D,   // [3] NominalPerformance
            0x04,   // [4] LowestNonlinearPerformance
            0x01,   // [5] LowestPerformance
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [6] Guaranteed
            ResourceTemplate () { Register (SystemMemory, 0x06, 0x00, 0x17D91320, 0x03) }, // [7] Desired (EPSS +0x320)
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [8] MinPerf
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [9] MaxPerf
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [10] PerfRedTol
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [11] TimeWindow
            0x00000000, // [12] CounterWraparound
            ResourceTemplate () { Register (FFixedHW, 0x40, 0x00, 0x0000000000000001, 0x04) }, // [13] ReferenceCounter
            ResourceTemplate () { Register (FFixedHW, 0x40, 0x00, 0x0000000000000000, 0x04) }, // [14] DeliveredCounter
            ResourceTemplate () { Register (SystemMemory, 0x01, 0x00, 0x17D91308, 0x03) }, // [15] PerfLimited
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [16] CPPCEnable
            0x00000000, // [17] AutonomousEnable
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [18] AutoActivityWindow
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [19] EPP
            0x0D,   // [20] ReferencePerformance
            0x016D, // [21] LowestFrequency (365 MHz)
            0x076D  // [22] NominalFrequency (1901 MHz)
        })
    }

    Scope (\_SB.CPU2)
    {
#ifdef UKE_NATIVE_WFI_LPI
        Method (_LPI, 0, NotSerialized) { Return (\_SB.ULPI) }
#endif

        Name (_PSD, Package (0x01)
        {
            Package (0x05) { 0x05, 0x00, 0x00, 0xFE, 0x03 }
        })
        Name (_CPC, Package (0x17)
        {
            0x17,   // NumEntries = 23
            0x03,   // Revision = 3
            0x0D,   // [2] HighestPerformance
            0x0D,   // [3] NominalPerformance
            0x04,   // [4] LowestNonlinearPerformance
            0x01,   // [5] LowestPerformance
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [6] Guaranteed
            ResourceTemplate () { Register (SystemMemory, 0x06, 0x00, 0x17D91320, 0x03) }, // [7] Desired (EPSS +0x320)
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [8] MinPerf
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [9] MaxPerf
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [10] PerfRedTol
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [11] TimeWindow
            0x00000000, // [12] CounterWraparound
            ResourceTemplate () { Register (FFixedHW, 0x40, 0x00, 0x0000000000000001, 0x04) }, // [13] ReferenceCounter
            ResourceTemplate () { Register (FFixedHW, 0x40, 0x00, 0x0000000000000000, 0x04) }, // [14] DeliveredCounter
            ResourceTemplate () { Register (SystemMemory, 0x01, 0x00, 0x17D91308, 0x03) }, // [15] PerfLimited
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [16] CPPCEnable
            0x00000000, // [17] AutonomousEnable
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [18] AutoActivityWindow
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [19] EPP
            0x0D,   // [20] ReferencePerformance
            0x016D, // [21] LowestFrequency (365 MHz)
            0x076D  // [22] NominalFrequency (1901 MHz)
        })
    }

    Scope (\_SB.CPU3)
    {
#ifdef UKE_NATIVE_WFI_LPI
        Method (_LPI, 0, NotSerialized) { Return (\_SB.ULPI) }
#endif

        Name (_PSD, Package (0x01)
        {
            Package (0x05) { 0x05, 0x00, 0x01, 0xFE, 0x04 }
        })
        Name (_CPC, Package (0x17)
        {
            0x17,   // NumEntries = 23
            0x03,   // Revision = 3
            0x11,   // [2] HighestPerformance
            0x11,   // [3] NominalPerformance
            0x04,   // [4] LowestNonlinearPerformance
            0x01,   // [5] LowestPerformance
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [6] Guaranteed
            ResourceTemplate () { Register (SystemMemory, 0x06, 0x00, 0x17D92320, 0x03) }, // [7] Desired (EPSS +0x320)
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [8] MinPerf
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [9] MaxPerf
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [10] PerfRedTol
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [11] TimeWindow
            0x00000000, // [12] CounterWraparound
            ResourceTemplate () { Register (FFixedHW, 0x40, 0x00, 0x0000000000000001, 0x04) }, // [13] ReferenceCounter
            ResourceTemplate () { Register (FFixedHW, 0x40, 0x00, 0x0000000000000000, 0x04) }, // [14] DeliveredCounter
            ResourceTemplate () { Register (SystemMemory, 0x01, 0x00, 0x17D92308, 0x03) }, // [15] PerfLimited
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [16] CPPCEnable
            0x00000000, // [17] AutonomousEnable
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [18] AutoActivityWindow
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [19] EPP
            0x11,   // [20] ReferencePerformance
            0x01E0, // [21] LowestFrequency (480 MHz)
            0x0A33  // [22] NominalFrequency (2611 MHz)
        })
    }

    Scope (\_SB.CPU4)
    {
#ifdef UKE_NATIVE_WFI_LPI
        Method (_LPI, 0, NotSerialized) { Return (\_SB.ULPI) }
#endif

        Name (_PSD, Package (0x01)
        {
            Package (0x05) { 0x05, 0x00, 0x01, 0xFE, 0x04 }
        })
        Name (_CPC, Package (0x17)
        {
            0x17,   // NumEntries = 23
            0x03,   // Revision = 3
            0x11,   // [2] HighestPerformance
            0x11,   // [3] NominalPerformance
            0x04,   // [4] LowestNonlinearPerformance
            0x01,   // [5] LowestPerformance
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [6] Guaranteed
            ResourceTemplate () { Register (SystemMemory, 0x06, 0x00, 0x17D92320, 0x03) }, // [7] Desired (EPSS +0x320)
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [8] MinPerf
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [9] MaxPerf
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [10] PerfRedTol
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [11] TimeWindow
            0x00000000, // [12] CounterWraparound
            ResourceTemplate () { Register (FFixedHW, 0x40, 0x00, 0x0000000000000001, 0x04) }, // [13] ReferenceCounter
            ResourceTemplate () { Register (FFixedHW, 0x40, 0x00, 0x0000000000000000, 0x04) }, // [14] DeliveredCounter
            ResourceTemplate () { Register (SystemMemory, 0x01, 0x00, 0x17D92308, 0x03) }, // [15] PerfLimited
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [16] CPPCEnable
            0x00000000, // [17] AutonomousEnable
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [18] AutoActivityWindow
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [19] EPP
            0x11,   // [20] ReferencePerformance
            0x01E0, // [21] LowestFrequency (480 MHz)
            0x0A33  // [22] NominalFrequency (2611 MHz)
        })
    }

    Scope (\_SB.CPU5)
    {
#ifdef UKE_NATIVE_WFI_LPI
        Method (_LPI, 0, NotSerialized) { Return (\_SB.ULPI) }
#endif

        Name (_PSD, Package (0x01)
        {
            Package (0x05) { 0x05, 0x00, 0x01, 0xFE, 0x04 }
        })
        Name (_CPC, Package (0x17)
        {
            0x17,   // NumEntries = 23
            0x03,   // Revision = 3
            0x11,   // [2] HighestPerformance
            0x11,   // [3] NominalPerformance
            0x04,   // [4] LowestNonlinearPerformance
            0x01,   // [5] LowestPerformance
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [6] Guaranteed
            ResourceTemplate () { Register (SystemMemory, 0x06, 0x00, 0x17D92320, 0x03) }, // [7] Desired (EPSS +0x320)
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [8] MinPerf
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [9] MaxPerf
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [10] PerfRedTol
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [11] TimeWindow
            0x00000000, // [12] CounterWraparound
            ResourceTemplate () { Register (FFixedHW, 0x40, 0x00, 0x0000000000000001, 0x04) }, // [13] ReferenceCounter
            ResourceTemplate () { Register (FFixedHW, 0x40, 0x00, 0x0000000000000000, 0x04) }, // [14] DeliveredCounter
            ResourceTemplate () { Register (SystemMemory, 0x01, 0x00, 0x17D92308, 0x03) }, // [15] PerfLimited
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [16] CPPCEnable
            0x00000000, // [17] AutonomousEnable
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [18] AutoActivityWindow
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [19] EPP
            0x11,   // [20] ReferencePerformance
            0x01E0, // [21] LowestFrequency (480 MHz)
            0x0A33  // [22] NominalFrequency (2611 MHz)
        })
    }

    Scope (\_SB.CPU6)
    {
#ifdef UKE_NATIVE_WFI_LPI
        Method (_LPI, 0, NotSerialized) { Return (\_SB.ULPI) }
#endif

        Name (_PSD, Package (0x01)
        {
            Package (0x05) { 0x05, 0x00, 0x01, 0xFE, 0x04 }
        })
        Name (_CPC, Package (0x17)
        {
            0x17,   // NumEntries = 23
            0x03,   // Revision = 3
            0x11,   // [2] HighestPerformance
            0x11,   // [3] NominalPerformance
            0x04,   // [4] LowestNonlinearPerformance
            0x01,   // [5] LowestPerformance
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [6] Guaranteed
            ResourceTemplate () { Register (SystemMemory, 0x06, 0x00, 0x17D92320, 0x03) }, // [7] Desired (EPSS +0x320)
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [8] MinPerf
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [9] MaxPerf
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [10] PerfRedTol
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [11] TimeWindow
            0x00000000, // [12] CounterWraparound
            ResourceTemplate () { Register (FFixedHW, 0x40, 0x00, 0x0000000000000001, 0x04) }, // [13] ReferenceCounter
            ResourceTemplate () { Register (FFixedHW, 0x40, 0x00, 0x0000000000000000, 0x04) }, // [14] DeliveredCounter
            ResourceTemplate () { Register (SystemMemory, 0x01, 0x00, 0x17D92308, 0x03) }, // [15] PerfLimited
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [16] CPPCEnable
            0x00000000, // [17] AutonomousEnable
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [18] AutoActivityWindow
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [19] EPP
            0x11,   // [20] ReferencePerformance
            0x01E0, // [21] LowestFrequency (480 MHz)
            0x0A33  // [22] NominalFrequency (2611 MHz)
        })
    }

    Scope (\_SB.CPU7)
    {
#ifdef UKE_NATIVE_WFI_LPI
        Method (_LPI, 0, NotSerialized) { Return (\_SB.ULPI) }
#endif

        Name (_PSD, Package (0x01)
        {
            Package (0x05) { 0x05, 0x00, 0x02, 0xFE, 0x01 }
        })
        Name (_CPC, Package (0x17)
        {
            0x17,   // NumEntries = 23
            0x03,   // Revision = 3
            0x0F,   // [2] HighestPerformance
            0x0F,   // [3] NominalPerformance
            0x04,   // [4] LowestNonlinearPerformance
            0x01,   // [5] LowestPerformance
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [6] Guaranteed
            ResourceTemplate () { Register (SystemMemory, 0x06, 0x00, 0x17D93320, 0x03) }, // [7] Desired (EPSS +0x320)
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [8] MinPerf
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [9] MaxPerf
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [10] PerfRedTol
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [11] TimeWindow
            0x00000000, // [12] CounterWraparound
            ResourceTemplate () { Register (FFixedHW, 0x40, 0x00, 0x0000000000000001, 0x04) }, // [13] ReferenceCounter
            ResourceTemplate () { Register (FFixedHW, 0x40, 0x00, 0x0000000000000000, 0x04) }, // [14] DeliveredCounter
            ResourceTemplate () { Register (SystemMemory, 0x01, 0x00, 0x17D93308, 0x03) }, // [15] PerfLimited
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [16] CPPCEnable
            0x00000000, // [17] AutonomousEnable
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [18] AutoActivityWindow
            ResourceTemplate () { Register (SystemMemory, 0x00, 0x00, 0x0000000000000000, ) }, // [19] EPP
            0x0F,   // [20] ReferencePerformance
            0x01E0, // [21] LowestFrequency (480 MHz)
            0x0AF3  // [22] NominalFrequency (2803 MHz)
        })
    }

}
