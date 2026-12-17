// SPDX-License-Identifier: BSD-2-Clause-Patent
#ifndef UKE_LPI_STAGE
#define UKE_LPI_STAGE 1
#endif
DefinitionBlock ("UkeCpuCppc_amu.aml", "SSDT", 2, "UKEWOA", "UKECPU  ", 1)
{
#if UKE_LPI_STAGE >= 3
    External (\_SB.CLUS, DeviceObj)
    Scope (\_SB.CLUS)
#else
    Scope (\_SB)
#endif
    {
        External (CPU0, DeviceObj)
        External (CPU1, DeviceObj)
        External (CPU2, DeviceObj)
        External (CPU3, DeviceObj)
        External (CPU4, DeviceObj)
        External (CPU5, DeviceObj)
        External (CPU6, DeviceObj)
        External (CPU7, DeviceObj)

        Scope (CPU0)
        {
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

        Scope (CPU1)
        {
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

        Scope (CPU2)
        {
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

        Scope (CPU3)
        {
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

        Scope (CPU4)
        {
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

        Scope (CPU5)
        {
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

        Scope (CPU6)
        {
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

        Scope (CPU7)
        {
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
}
