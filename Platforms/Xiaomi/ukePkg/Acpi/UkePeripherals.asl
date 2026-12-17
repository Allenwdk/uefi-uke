// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// UkePeripherals.asl
// Verified SM7675 peripheral bus & controller SSDT for Xiaomi Pad 7 (xiaomi-uke).
// All addresses, register spans, and GIC SPI (+32 = GSI) numbers verified against
// uke-cliffs7-board.dts & linux/pinctrl-cliffs.c.
//
// Experimental IDs (UKEG0001 / UKEU0006 / UKES0004 / UKET0001 / UKEI* / UKEK0001 / UKEL0001 / UKEH0001 / UKEB0001) avoid binding
// incompatible foreign-SoC Qualcomm binaries until each Windows bus driver is validated.
//
DefinitionBlock ("UkePeripherals.aml", "SSDT", 2, "XIAOMI", "UKEPERI", 1)
{
    Scope (\_SB)
    {
        //
        // SM7675 TLMM GPIO Controller (179 pins: 0..178)
        // DTS pinctrl@f000000: reg <0x0f000000 0x1000000>, IRQ GIC_SPI 0xD0 -> GSI 0xF0 (240)
        // pinctrl-cliffs.c: REG_BASE = 0x100000 -> pin 0 starts at 0x0F100000, span 179 * 0x1000 = 0x000B3000.
        // Matched by clean-room driver drivers/uke-gpio (ACPI\UKEG0001).
        //
        Device (GIO0)
        {
            Name (_HID, "UKEG0001")
            Name (_UID, Zero)

            Method (_STA, 0, NotSerialized)
            {
                Return (0x0F)
            }

            Name (_CRS, ResourceTemplate ()
            {
                Memory32Fixed (ReadWrite, 0x0F100000, 0x000B3000)
                // TLMM's runtime summary is a direct SPI. Wake uses per-pin
                // PDC routes, so do not mark every GPIO as a wake source.
                Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, ,, )
                {
                    0x000000F0
                }
            })
        }

        //
        // QUPv3 SE6 Debug UART (qcom,qup_uart@a94000)
        // DTS: reg <0x00a94000 0x4000>, GIC_SPI 0x166 -> GSI 0x186 (390)
        // Matched by clean-room SerCx2 driver drivers/uke-qup-uart (ACPI\UKEU0006).
        //
        Device (UAR6)
        {
            Name (_HID, "UKEU0006")
            Name (_UID, 6)
            Name (_DEP, Package () { \_SB.GIO0 })

            Method (_STA, 0, NotSerialized)
            {
                Return (0x0F)
            }

            Name (_CRS, ResourceTemplate ()
            {
                Memory32Fixed (ReadWrite, 0x00A94000, 0x00004000)
                Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive, ,, )
                {
                    0x00000186
                }
            })
        }

        //
        // QUPv3 SE4 Touch SPI (spi@a90000) -> Novatek NT36532 TDDI THP (novatek@0)
        // DTS: reg <0x00a90000 0x4000>, GIC_SPI 0x165 -> GSI 0x185 (389)
        // Note: uke-cliffs7-board.dts novatek@0 specifies spi-max-frequency = 0x124F800 (19.2 MHz),
        //       novatek,irq-gpio = GPIO 54 (0x36, flags 0x2001 Rising Edge),
        //       novatek,lcd_id-gpio = GPIO 26 (0x1A).
        //       (Corrects older uke-hw-inventory.csv L15 note listing GPIO 152 / 0x98.)
        //
        Device (SPI4)
        {
            Name (_HID, "UKES0004")
            Name (_UID, 4)
            Name (_DEP, Package () { \_SB.GIO0 })

            Method (_STA, 0, NotSerialized)
            {
                Return (0x0F)
            }

            Name (_CRS, ResourceTemplate ()
            {
                Memory32Fixed (ReadWrite, 0x00A90000, 0x00004000)
                Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive, ,, )
                {
                    0x00000185
                }
            })

            Device (TCH0)
            {
                Name (_HID, "UKET0001")
                Name (_UID, Zero)
                Name (_DEP, Package () { \_SB.GIO0, \_SB.SPI4 })

                Method (_STA, 0, NotSerialized)
                {
                    Return (0x0F)
                }

                Name (_CRS, ResourceTemplate ()
                {
                    SPISerialBusV2 (
                        0,
                        PolarityLow,
                        FourWireMode,
                        8,
                        ControllerInitiated,
                        19200000,
                        ClockPolarityLow,
                        ClockPhaseFirst,
                        "\\_SB.SPI4",
                        0,
                        ResourceConsumer,
                        ,
                    )
                    GpioInt (Edge, ActiveHigh, Exclusive, PullNone, 0, "\\_SB.GIO0", 0, ResourceConsumer, , )
                    {
                        54
                    }
                    GpioIo (Exclusive, PullDefault, 0, 0, IoRestrictionInputOnly, "\\_SB.GIO0", 0, ResourceConsumer, , )
                    {
                        26
                    }
                })
            }
        }

        //
        // QUPv3 SE0 I2C (i2c@a80000: ktz8866@11 backlight, wcd939x@0e audio/USB-C SBU)
        // DTS: reg <0x00a80000 0x4000>, GIC_SPI 0x161 -> GSI 0x181 (385)
        //
        Device (I2C0)
        {
            Name (_HID, "UKEI0000")
            Name (_UID, Zero)
            Name (_DEP, Package () { \_SB.GIO0 })

            Method (_STA, 0, NotSerialized)
            {
                Return (0x0F)
            }

            Name (_CRS, ResourceTemplate ()
            {
                Memory32Fixed (ReadWrite, 0x00A80000, 0x00004000)
                Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive, ,, )
                {
                    0x00000181
                }
            })
        }

        //
        // QUPv3 SE3 I2C (i2c@a8c000: nanosic@4c pogo keyboard / touchpad MCU)
        // DTS: reg <0x00a8c000 0x4000>, GIC_SPI 0x164 -> GSI 0x184 (388)
        //
        Device (I2C3)
        {
            Name (_HID, "UKEI0003")
            Name (_UID, 3)
            Name (_DEP, Package () { \_SB.GIO0 })

            Method (_STA, 0, NotSerialized)
            {
                Return (0x0F)
            }

            Name (_CRS, ResourceTemplate ()
            {
                Memory32Fixed (ReadWrite, 0x00A8C000, 0x00004000)
                Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive, ,, )
                {
                    0x00000184
                }
            })

            Device (KBD0)
            {
                Name (_HID, "UKEK0001")
                Name (_UID, Zero)
                Name (_S0W, Zero)
                Name (_DEP, Package () { \_SB.GIO0, \_SB.I2C3 })

                Method (_STA, 0, NotSerialized)
                {
                    Return (0x0F)
                }

                Name (_CRS, ResourceTemplate ()
                {
                    I2cSerialBusV2 (
                        0x004C,
                        ControllerInitiated,
                        400000,
                        AddressingMode7Bit,
                        "\\_SB.I2C3",
                        0,
                        ResourceConsumer,
                        ,
                    )
                    // Keep the sole interrupt at resource 1, rising edge.
                    // UkePdcWakeDxe routes GPIO 116 via PDC 145 -> GIC SPI 0x0F6 -> GSIV 0x116.
                    Interrupt (ResourceConsumer, Edge, ActiveHigh, ExclusiveAndWake, ,, )
                    {
                        0x00000116
                    }
                    // sleep_pin = GPIO 98 (0x62), reset_pin = GPIO 127 (0x7F), status_pin = GPIO 128 (0x80)
                    GpioIo (Exclusive, PullDefault, 0, 0, IoRestrictionOutputOnly, "\\_SB.GIO0", 0, ResourceConsumer, , )
                    {
                        98,
                        127
                    }
                    GpioIo (Exclusive, PullDefault, 0, 0, IoRestrictionInputOnly, "\\_SB.GIO0", 0, ResourceConsumer, , )
                    {
                        128
                    }
                })
            }
        }

        //
        // QUPv3_1 SE4 I2C (i2c@890000: ktz8866@11, fm19511 ntag@57)
        // DTS: reg <0x00890000 0x4000>, GIC_SPI 0x24A -> GSI 0x26A (618)
        //
        Device (I2CA)
        {
            Name (_HID, "UKEI000A")
            Name (_UID, 10)
            Name (_DEP, Package () { \_SB.GIO0 })

            Method (_STA, 0, NotSerialized)
            {
                Return (0x0F)
            }

            Name (_CRS, ResourceTemplate ()
            {
                Memory32Fixed (ReadWrite, 0x00890000, 0x00004000)
                Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive, ,, )
                {
                    0x0000026A
                }
            })

            //
            // Fudan Micro FM19511 Passive Type-2 NFC Tag / Tap-to-Share (I2CA @ 0x57, 400 kHz)
            // DTS: i2c@890000/fm19511@57; live silicon ACK verified on Pad 7.
            //
            Device (NFC0)
            {
                Name (_HID, "UKEN0001")
                Name (_UID, Zero)
                Name (_DEP, Package () { \_SB.I2CA })

                Method (_STA, 0, NotSerialized)
                {
                    Return (0x0F)
                }

                Name (_CRS, ResourceTemplate ()
                {
                    I2cSerialBusV2 (
                        0x0057,
                        ControllerInitiated,
                        400000,
                        AddressingMode7Bit,
                        "\\_SB.I2CA",
                        0,
                        ResourceConsumer,
                        ,
                    )
                })
            }
        }

        //
        // Dual KTZ8866 LCD Backlight Controllers (I2C0 @ 0x11 + I2CA @ 0x11, 400 kHz)
        // DTS: i2c@a80000/ktz8866@11 and i2c@890000/ktz8866@11
        // Matched by clean-room driver drivers/uke-backlight (ACPI\UKEL0001;
        // note: ACPI _HID requires 4 hex digits in suffix so UKEBL001 fails iasl Error 6035 & acpi.sys).
        // Order: I2C0 MUST precede I2CA so SpbTargets[0]=I2C0 and SpbTargets[1]=I2CA.
        //
        Device (BKL0)
        {
            Name (_HID, "UKEL0001")
            Name (_UID, Zero)
            Name (_DEP, Package () { \_SB.I2C0, \_SB.I2CA })

            Method (_STA, 0, NotSerialized)
            {
                Return (0x0F)
            }

            Name (_CRS, ResourceTemplate ()
            {
                I2cSerialBusV2 (
                    0x0011,
                    ControllerInitiated,
                    400000,
                    AddressingMode7Bit,
                    "\\_SB.I2C0",
                    0,
                    ResourceConsumer,
                    ,
                )
                I2cSerialBusV2 (
                    0x0011,
                    ControllerInitiated,
                    400000,
                    AddressingMode7Bit,
                    "\\_SB.I2CA",
                    0,
                    ResourceConsumer,
                    ,
                )
            })
        }

        //
        // SM7675 USB Type-C PHY / SMMU / eUSB2 Repeater / WCD939x D+/D- Switch Companion
        // DTS: i2c@a80000/wcd939x_i2c@e (addr 0x0E, reset-gpios = GPIO 119 / 0x77),
        //      qcom,pm7550ba@7/eusb2-repeater@fd00, apps_smmu@15000000 SID 0x40.
        // Matched by clean-room driver drivers/uke-usb-phy (ACPI\UKEU0001).
        //
        Device (USBP)
        {
            Name (_HID, "UKEU0001")
            Name (_UID, Zero)
            Name (_S0W, Zero)
            Name (_DEP, Package () { \_SB.GIO0, \_SB.I2C0 })

            Method (_STA, 0, NotSerialized)
            {
                Return (0x0F)
            }

            Name (_CRS, ResourceTemplate ()
            {
                I2cSerialBusV2 (
                    0x000E,
                    ControllerInitiated,
                    400000,
                    AddressingMode7Bit,
                    "\\_SB.I2C0",
                    0,
                    ResourceConsumer,
                    ,
                )
                GpioIo (Exclusive, PullDefault, 0, 0, IoRestrictionOutputOnly, "\\_SB.GIO0", 0, ResourceConsumer, , )
                {
                    119
                }

                // Keep I2C and reset at 0/1. USBP resources 2/3/4 are PHY
                // IRQs 0/1/2 (DP, DM, SS). uke-usb-phy currently skips
                // non-connection resources. Arming these requires its ISR.
                Interrupt (ResourceConsumer, Edge, ActiveHigh, ExclusiveAndWake) { 0x0000020E }
                Interrupt (ResourceConsumer, Edge, ActiveHigh, ExclusiveAndWake) { 0x0000020F }
                Interrupt (ResourceConsumer, Level, ActiveHigh, ExclusiveAndWake) { 0x00000211 }
            })
        }

        //
        // Dual Hall Switch Sensors (lid_hall = GPIO 99, table_hall = GPIO 100, active-low)
        // DTS: xiaomi_hall/lid_hall (GPIO 99 / 0x63), table_hall (GPIO 100 / 0x64), flags 0x01
        // Matched by clean-room driver drivers/uke-hall (ACPI\UKEH0001).
        // On SM7675, GPIO 99 has EGPIO_PRESENT=0, TARGET_PROC=NONE and WAKEUP_PRESENT=1.
        // UkePdcWakeDxe routes both lid edges through PDC 125 -> GIC SPI 0x03F -> GSIV 0x05F.
        // Each edge produces a rising pulse. GPIO 100 is polled via GpioIo only with the screen on.
        //
        Device (HAL0)
        {
            Name (_HID, "UKEH0001")
            Name (_UID, Zero)
            Name (_S0W, Zero)
            Name (_DEP, Package () { \_SB.GIO0 })

            Method (_STA, 0, NotSerialized)
            {
                Return (0x0F)
            }

            Name (_CRS, ResourceTemplate ()
            {
                GpioIo (Exclusive, PullDefault, 0, 0, IoRestrictionInputOnly, "\\_SB.GIO0", 0, ResourceConsumer, , )
                {
                    99,
                    100
                }
                Interrupt (ResourceConsumer, Edge, ActiveHigh, ExclusiveAndWake, ,, )
                {
                    0x0000005F
                }
            })
        }

        //
        // GPIO-less Laptop/Slate Mode Indicator (msgpiowin32.sys injection interface)
        // Exposes GUID_GPIOBUTTONS_LAPTOPSLATE_INTERFACE ({317fc439-3f77-41c8-b09e-08ad63272aa3})
        // for uke_kbd (ACPI\UKEK0001) to inject Laptop (1) / Slate (0) posture from Pogo attach state.
        //
        Device (SLAT)
        {
            Name (_HID, "UKES0060")
            Name (_CID, EisaId ("PNP0C60"))
            Name (_UID, Zero)

            Method (_STA, 0, NotSerialized)
            {
                Return (0x0F)
            }
        }

        //
        // SM7675 SPMI PMIC Arbiter v7 Unified Bus Controller (core / cnfg / obsrvr / chnls)
        // Enumerates UKE\SPMI_BUTTONS, UKE\SPMI_BATTERY, UKE\SPMI_RTC via GUID_UKE_SPMI_BUS_INTERFACE.
        // DTS qcom,spmi@c42d000:
        //   core   = 0x0C400000 (0x00003000)
        //   cnfg   = 0x0C42D000 (0x00004000)
        //   obsrvr = 0x0C440000 (0x00080000)
        //   chnls  = 0x0C500000 (0x00400000)
        // Matched by clean-room driver drivers/uke-spmi (ACPI\UKEM0001).
        //
        Device (SPMI)
        {
            Name (_HID, "UKEM0001")
            Name (_UID, Zero)

            Method (_STA, 0, NotSerialized)
            {
                Return (0x0F)
            }

            // PMIC PON and RTC share periph_irq (PDC 1 -> SPI 0x1E1).
            // The arbiter and its passive ISR need D0 to service the line.
            Name (_S0W, Zero)

            Name (_CRS, ResourceTemplate ()
            {
                Memory32Fixed (ReadWrite, 0x0C400000, 0x00003000)
                Memory32Fixed (ReadWrite, 0x0C42D000, 0x00004000)
                Memory32Fixed (ReadWrite, 0x0C440000, 0x00080000)
                Memory32Fixed (ReadWrite, 0x0C500000, 0x00400000)
                Memory32Fixed (ReadWrite, 0x0C4C0000, 0x00010000)
                Interrupt (ResourceConsumer, Level, ActiveHigh, ExclusiveAndWake, ,, )
                {
                    0x00000201
                }
            })
        }

        //
        // SM7675 TSENS v2 Thermal Sensors (TSENS0 14ch, TSENS1 16ch, TSENS2 5ch = 35 sensors)
        // Verified against DTS, Pad 7 qcom_tsens.ko, and hyp.img (SROT regions are Stage-2 ReadOnly).
        // Matched by clean-room driver drivers/uke-tsens (ACPI\UKET0002).
        //
        Device (TSEN)
        {
            Name (_HID, "UKET0002")
            Name (_UID, Zero)

            Method (_STA, 0, NotSerialized)
            {
                Return (0x0F)
            }

            Name (_CRS, ResourceTemplate ()
            {
                Memory32Fixed (ReadWrite, 0x0C228000, 0x00001000)
                Memory32Fixed (ReadOnly,  0x0C222000, 0x00001000)
                Memory32Fixed (ReadWrite, 0x0C229000, 0x00001000)
                Memory32Fixed (ReadOnly,  0x0C223000, 0x00001000)
                Memory32Fixed (ReadWrite, 0x0C22A000, 0x00001000)
                Memory32Fixed (ReadOnly,  0x0C224000, 0x00001000)
            })
        }

        //
        // SM7675 QCA6750 WPSS / IPCC MPROC APPS + SMEM + Gate F2b PIL / SMMU / CE Device
        // DTS & live Gate F2a silicon verified (2026-11-22):
        //   [0] ipcc@406000 (MPROC APPS)  : reg <0x00406000 0x00001000>, GIC_SPI 0xE5 -> GSI 0x105 (261)
        //   [1] smem@81d00000             : reg <0x81D00000 0x00200000> (2 MiB)
        //   [2] cmd-db@81c60000           : reg <0x81C60000 0x00020000> (AOP CmdDb 128 KiB)
        //   [3] apps-rsc drv-2 @ 17a20000 : reg <0x17A20000 0x00010000> (APPS RSC drv-2 64 KiB)
        //   [4] aoss-qmp@c300000          : reg <0x0C300000 0x00001000> (AOSS QMP Mailbox 4 KiB)
        //   [5] tcsr-mutex-3@1f43000      : reg <0x01F43000 0x00001000> (TCSR HW Spinlock 3 4 KiB)
        //   [6] apps-smmu@15000000        : reg <0x15000000 0x00100000> (apps-smmu 1 MiB GR0/GR1 + HLOS CBs @ +0x80000)
        //   IRQ[0]      Level Shared      : GSI 0x105 (261) IPCC MPROC APPS (GIC_SPI 0xE5)
        //   IRQ[1]      Edge Exclusive    : GSI 0x0E8 (232) WPSS wdog (GIC_SPI 0xC8)
        //   IRQ[2..11]  Edge Exclusive    : GSI 0x320..0x329 (800..809) WCN6750 CE0..CE9 MSI (GIC_SPI 0x300..0x309)
        //   Note: ACPI Spec 6.4.3.6 requires Interrupt Table Length == 1 in _CRS so Windows acpi.sys
        //         delivers 12 distinct CmResourceTypeInterrupt descriptors rather than IO_RESOURCE_ALTERNATIVEs.
        //   DMA coherent                  : _CCA = 1
        // Matched by clean-room driver drivers/uke-wpss (ACPI\UKEW6750).
        //
        Device (WCN0)
        {
            Name (_HID, "UKEW6750")
            Name (_UID, Zero)
            Name (_CCA, One)

            Method (_STA, 0, NotSerialized)
            {
                Return (0x0F)
            }

            Name (_CRS, ResourceTemplate ()
            {
                Memory32Fixed (ReadWrite, 0x00406000, 0x00001000)  // [0] IPCC MPROC APPS
                Memory32Fixed (ReadWrite, 0x81D00000, 0x00200000)  // [1] SMEM 2 MiB
                Memory32Fixed (ReadWrite, 0x81C60000, 0x00020000)  // [2] AOP CmdDb 128 KiB
                Memory32Fixed (ReadWrite, 0x17A20000, 0x00010000)  // [3] APPS RSC drv-2 64 KiB
                Memory32Fixed (ReadWrite, 0x0C300000, 0x00001000)  // [4] AOSS QMP Mailbox
                Memory32Fixed (ReadWrite, 0x01F43000, 0x00001000)  // [5] TCSR HW Spinlock 3
                Memory32Fixed (ReadWrite, 0x15000000, 0x00100000)  // [6] apps-smmu 1 MiB window (GR0/GR1 + HLOS CBs @ +0x80000)
                Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, ,, )
                {
                    0x00000105  // [0] IPCC MPROC APPS (GSI 261)
                }
                Interrupt (ResourceConsumer, Edge, ActiveHigh, Exclusive, ,, )
                {
                    0x000000E8  // [1] WPSS wdog (GSI 232)
                }
                Interrupt (ResourceConsumer, Edge, ActiveHigh, Exclusive, ,, )
                {
                    0x00000320  // [2] WCN6750 CE0 MSI (GSI 800)
                }
                Interrupt (ResourceConsumer, Edge, ActiveHigh, Exclusive, ,, )
                {
                    0x00000321  // [3] WCN6750 CE1 MSI (GSI 801)
                }
                Interrupt (ResourceConsumer, Edge, ActiveHigh, Exclusive, ,, )
                {
                    0x00000322  // [4] WCN6750 CE2 MSI (GSI 802)
                }
                Interrupt (ResourceConsumer, Edge, ActiveHigh, Exclusive, ,, )
                {
                    0x00000323  // [5] WCN6750 CE3 MSI (GSI 803)
                }
                Interrupt (ResourceConsumer, Edge, ActiveHigh, Exclusive, ,, )
                {
                    0x00000324  // [6] WCN6750 CE4 MSI (GSI 804)
                }
                Interrupt (ResourceConsumer, Edge, ActiveHigh, Exclusive, ,, )
                {
                    0x00000325  // [7] WCN6750 CE5 MSI (GSI 805)
                }
                Interrupt (ResourceConsumer, Edge, ActiveHigh, Exclusive, ,, )
                {
                    0x00000326  // [8] WCN6750 CE6 MSI (GSI 806)
                }
                Interrupt (ResourceConsumer, Edge, ActiveHigh, Exclusive, ,, )
                {
                    0x00000327  // [9] WCN6750 CE7 MSI (GSI 807)
                }
                Interrupt (ResourceConsumer, Edge, ActiveHigh, Exclusive, ,, )
                {
                    0x00000328  // [10] WCN6750 CE8 MSI (GSI 808)
                }
                Interrupt (ResourceConsumer, Edge, ActiveHigh, Exclusive, ,, )
                {
                    0x00000329  // [11] WCN6750 CE9 MSI (GSI 809)
                }
            })
        }

        //
        // Stage 1: WCN6750 Native Bluetooth BTHX Bus Driver (QUPv3_1 SE2 UART @ 0x00888000)
        // DTS: serial@888000, GIC_SPI 0x248 -> GSI 0x268 (616), GPIO 40..43 (CTS/RFR/TX/RX)
        // Matched by clean-room driver drivers/uke-bt (ACPI\UKEB0002).
        //
        Device (BTH0)
        {
            Name (_HID, "UKEB0002")
            Name (_UID, Zero)
            Name (_DEP, Package () { \_SB.GIO0, \_SB.WCN0 })

            Method (_STA, 0, NotSerialized)
            {
                Return (0x0F)
            }

            Name (_CRS, ResourceTemplate ()
            {
                Memory32Fixed (ReadWrite, 0x00888000, 0x00004000)
                Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive, ,, )
                {
                    0x00000268
                }
            })
        }

        //
        // Stage 2: SM7675 ADSP Core Subsystem (TZ PAS PIL 1/36, SMP2P 429/443, GLINK, GPR, QRTR)
        // Matched by clean-room driver drivers/uke-adsp (ACPI\UKEA0000).
        //
        Device (ADSP)
        {
            Name (_HID, "UKEA0000")
            Name (_UID, Zero)
            Name (_CCA, One)

            Method (_STA, 0, NotSerialized)
            {
                Return (0x0F)
            }
        }

        //
        // Stage 3: SM7675 AudioReach + 4x FourSemi FS19xx Speakers + WCD939x Mic PortCls WaveRT
        // Matched by clean-room driver drivers/uke-audio (ACPI\UKEA0001).
        // uke-audio directly owns the I2C controller for the four speaker amplifiers.
        //
        Device (AUD0)
        {
            Name (_HID, "UKEA0001")
            Name (_UID, Zero)
            Name (_DEP, Package () { \_SB.ADSP, \_SB.GIO0 })

            Method (_STA, 0, NotSerialized)
            {
                Return (0x0F)
            }
        }

        //
        // Stage 4: SM7675 ADSP SSC (QMI Service 400) -> Windows SensorsCx Sensor Hub
        // Matched by clean-room UMDF 2.33 driver drivers/uke-sensors (ACPI\UKES0005).
        //
        Device (SNS0)
        {
            Name (_HID, "UKES0005")
            Name (_UID, Zero)
            Name (_DEP, Package () { \_SB.ADSP })

            Method (_STA, 0, NotSerialized)
            {
                Return (0x0F)
            }
        }

        //
        // Stage 5: QUPv3_0 SE1 SPI 38 kHz Infrared Blaster (spi@a84000, GPIO 4..7)
        // DTS: spi@a84000/ir-spi@0, GIC_SPI 0x162 -> GSI 0x182 (386)
        // Matched by clean-room driver drivers/uke-ir (ACPI\UKEI0001).
        //
        Device (IR00)
        {
            Name (_HID, "UKEI0001")
            Name (_UID, Zero)
            Name (_DEP, Package () { \_SB.GIO0 })

            Method (_STA, 0, NotSerialized)
            {
                Return (0x0F)
            }

            Name (_CRS, ResourceTemplate ()
            {
                Memory32Fixed (ReadWrite, 0x00A84000, 0x00004000)
                Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive, ,, )
                {
                    0x00000182
                }
            })
        }
    
        // Integrated stylus digitizer (Novatek 0x1D hand frames + BLE pressure via UkePenBridge)
        Device (PEN0)
        {
            Name (_HID, "UKEP0001")
            Name (_UID, 0)
            Name (_STA, 0x0F)
        }

        // QUPv3_1 SE0 I2C (i2c@0x00880000) used by the front camera and its EEPROM
        Device (I2C8)
        {
            Name (_HID, "UKEI0008")
            Name (_UID, 0)
            Name (_CCA, 1)
            Name (_CRS, ResourceTemplate ()
            {
                Memory32Fixed (ReadWrite, 0x00880000, 0x00004000)
                Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive) { 0x195 }
            })
        }

        // Dual camera AVStream PDO (Rear OV13B10 + Front OV08D10 on shared CCI0)
        Device (CAMR)
        {
            Name (_HID, "UKEC0001")
            Name (_UID, 0)
            Name (_STA, 0x0F)
            Name (_CCA, 0)
            Name (_DEP, Package () { \_SB.I2C8, \_SB.GIO0 })
            Name (_CRS, ResourceTemplate ()
            {
                Memory32Fixed (ReadWrite, 0x0AC15000, 0x00001000)
                Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive) { 0x1CA }
                GpioIo (Exclusive, PullDefault, 0, 0, IoRestrictionOutputOnly,
                        "\\_SB.GIO0", 0, ResourceConsumer) { 14 }
                GpioIo (Exclusive, PullDefault, 0, 0, IoRestrictionOutputOnly,
                        "\\_SB.GIO0", 0, ResourceConsumer) { 79 }
                I2cSerialBusV2 (0x0010, ControllerInitiated, 0x00061A80,
                                AddressingMode7Bit, "\\_SB.I2C8",
                                0, ResourceConsumer, , Exclusive)
                GpioIo (Exclusive, PullDefault, 0, 0, IoRestrictionOutputOnly,
                        "\\_SB.GIO0", 0, ResourceConsumer) { 3 }
                GpioIo (Exclusive, PullDefault, 0, 0, IoRestrictionOutputOnly,
                        "\\_SB.GIO0", 0, ResourceConsumer) { 160 }
            })
        }

        //
        // Qualcomm Adreno 732 GPU (SM7675 / Cliffs) for SharkyWoA Adreno732 WDDM 2.7 KMD
        // KGSL MMIO + GMU Core + GPUCC + KGSL-SMMU + GIC_SPI 300 (GSIV 0x14C)
        //
        Device (GPU0)
        {
            Name (_HID, "QCOM0732")
            Name (_CID, "UKE0732")
            Name (_UID, Zero)
            Name (_CCA, Zero)
            Name (_S0W, 0x03)

            Method (_STA, 0, NotSerialized)
            {
                Return (0x0F)
            }

            Name (_CRS, ResourceTemplate ()
            {
                Memory32Fixed (ReadWrite, 0x03D00000, 0x00040000)
                Memory32Fixed (ReadWrite, 0x03D6A000, 0x00016000)
                Memory32Fixed (ReadWrite, 0x03D90000, 0x0000A000)
                Memory32Fixed (ReadWrite, 0x03DA0000, 0x00040000)
                Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive, ,, )
                {
                    0x0000014C
                }
                Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive, ,, )
                {
                    0x00000073
                }
            })
        }

        //
        // Qualcomm SM7675 Iris v3 VPU (vpu30_2v) + VIDEO_CC
        // VPU MMIO (0x0AA00000, 960 KiB) + VIDEO_CC (0x0AAF0000, 64 KiB) + GIC_SPI 174 (GSIV 0xCE)
        //
        Device (VID0)
        {
            Name (_HID, "QCOM0733")
            Name (_CID, "UKEV0001")
            Name (_UID, Zero)
            Name (_CCA, One)
            Name (_S0W, 0x03)

            Method (_STA, 0, NotSerialized)
            {
                Return (0x0F)
            }

            Name (_CRS, ResourceTemplate ()
            {
                Memory32Fixed (ReadWrite, 0x0AA00000, 0x000F0000)
                Memory32Fixed (ReadWrite, 0x0AAF0000, 0x00010000)
                Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive, ,, )
                {
                    0x000000CE
                }
            })
        }
}
}
