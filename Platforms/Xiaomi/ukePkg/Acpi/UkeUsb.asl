// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// UkeUsb.asl
// SM7675 Synopsys DWC3 Dual-Role USB Role Switch (URS0 -> USB0 / UFN0) for xiaomi-uke.
// Hardware evidence (uke-cliffs7-board.dts ssusb@a600000 / dwc3@a600000):
//   - MMIO         : 0x0A600000, size 0x00100000
//   - dwc3 IRQ     : GIC_SPI 0x85 level-high -> GSI 0x85 + 32 = 0xA5 (165)
//   - pwr_event IRQ: GIC_SPI 0x82 level-high -> GSI 0x82 + 32 = 0xA2 (162)
//   - DMA          : _CCA = 0 (required by Windows URS/USBXHCI PrepareHardware; _CCA = 1 triggers 0xC000000D)
// Self-contained SSDT (no external \_SB.PSUB or \_SB.CCST dependencies).
// Preserve the inbox role contract. URS0 owns MMIO, USB0 (D0 wake) and
// UFN0 (D3 wake) each have just DWC3 IRQ 0 at GSIV 0xA5. PDC PHY wake
// lines belong to \_SB.USBP (UKEU0001) in UkePeripherals.asl.
// Physical note: External Type-C 5V VBUS depends on UEFI PMIC/GLINK VBUS enablement or powered hub.
//
DefinitionBlock ("UkeUsb.aml", "SSDT", 2, "XIAOMI", "UKEUSB", 1)
{
    Scope (\_SB)
    {
        Device (URS0)
        {
            Name (_HID, "PNP0CA1")
            Name (_CID, "QCOMFFE1")
            Name (_UID, Zero)
            Name (_CCA, Zero)

            Name (_CRS, ResourceTemplate ()
            {
                Memory32Fixed (ReadWrite, 0x0A600000, 0x00100000)
            })

            Method (_STA, 0, NotSerialized)
            {
                Return (0x0F)
            }

            //
            // Child 0: USB Host Controller (usbxhci.inf via urssynopsys role switch)
            //
            Device (USB0)
            {
                Name (_ADR, Zero)
                Name (_CCA, Zero)
                Name (_S0W, 0)

                OperationRegion (DWC3, SystemMemory, 0x0A60C100, 0x0200)
                Field (DWC3, DWordAcc, NoLock, Preserve)
                {
                    Offset (0x0C),
                    GRXT, 32,
                    GCTL, 32,
                    Offset (0x100),
                    GU2P, 32,
                    Offset (0x1C0),
                    GU3P, 32
                }

                OperationRegion (QSCR, SystemMemory, 0x0A6F8800, 0x0100)
                Field (QSCR, DWordAcc, NoLock, Preserve)
                {
                    Offset (0x58),
                    QIST, 32,
                    QIMK, 32
                }

                Name (_CRS, ResourceTemplate ()
                {
                    Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, ,, )
                    {
                        0x000000A5
                    }
                })

                Device (RHUB)
                {
                    Name (_ADR, Zero)

                    Device (PRT1)
                    {
                        Name (_ADR, One)

                        Name (_UPC, Package ()
                        {
                            1, // Connectable
                            9, // Type-C USB2/SS
                            0,
                            0
                        })

                        Name (_PLD, Package ()
                        {
                            Buffer ()
                            {
                                0x82,
                                0x00, 0x00, 0x00,
                                0x00, 0x00, 0x00, 0x00,
                                0x69,
                                0x0C,
                                0x00, 0x00,
                                0x00, 0x00, 0x00, 0x00,
                                0xFF, 0xFF, 0xFF, 0xFF
                            }
                        })

                        Method (_DSM, 4, Serialized)
                        {
                            If (LEqual (Arg0, ToUUID ("CE2EE385-00E6-48CB-9F05-2EDB927C4899")))
                            {
                                Switch (ToInteger (Arg2))
                                {
                                    Case (0)
                                    {
                                        If (LEqual (ToInteger (Arg1), Zero))
                                        {
                                            Return (Buffer () { 0x21 })
                                        }
                                        Return (Buffer () { 0x01 })
                                    }
                                    Case (5)
                                    {
                                        // Disable U1/U2 SuperSpeed link power transitions (matches SM7675 snps,dis-u1/u2-entry-quirk)
                                        Return (0x01)
                                    }
                                    Default
                                    {
                                        Return (Buffer () { 0x00 })
                                    }
                                }
                            }

                            Return (Buffer () { 0x00 })
                        }
                    }

                    Device (PRT2)
                    {
                        Name (_ADR, 0x02)

                        Name (_UPC, Package ()
                        {
                            1, // Connectable
                            9, // Type-C USB2/SS
                            0,
                            0
                        })

                        Name (_PLD, Package ()
                        {
                            Buffer ()
                            {
                                0x82,
                                0x00, 0x00, 0x00,
                                0x00, 0x00, 0x00, 0x00,
                                0x69,
                                0x0C,
                                0x00, 0x00,
                                0x00, 0x00, 0x00, 0x00,
                                0xFF, 0xFF, 0xFF, 0xFF
                            }
                        })

                        Method (_DSM, 4, Serialized)
                        {
                            If (LEqual (Arg0, ToUUID ("CE2EE385-00E6-48CB-9F05-2EDB927C4899")))
                            {
                                Switch (ToInteger (Arg2))
                                {
                                    Case (0)
                                    {
                                        If (LEqual (ToInteger (Arg1), Zero))
                                        {
                                            Return (Buffer () { 0x21 })
                                        }
                                        Return (Buffer () { 0x01 })
                                    }
                                    Case (5)
                                    {
                                        // Disable U1/U2 SuperSpeed link power transitions (matches SM7675 snps,dis-u1/u2-entry-quirk)
                                        Return (0x01)
                                    }
                                    Default
                                    {
                                        Return (Buffer () { 0x00 })
                                    }
                                }
                            }

                            Return (Buffer () { 0x00 })
                        }
                    }
                }

                Method (_STA, 0, NotSerialized)
                {
                    Return (0x0F)
                }

                Method (_DSM, 4, Serialized)
                {
                    If (LEqual (Arg0, ToUUID ("CE2EE385-00E6-48CB-9F05-2EDB927C4899")))
                    {
                        Switch (ToInteger (Arg2))
                        {
                            Case (0)
                            {
                                If (LEqual (ToInteger (Arg1), Zero))
                                {
                                    Return (Buffer () { 0x1F })
                                }
                                Return (Buffer () { 0x01 })
                            }
                            Case (1)
                            {
                                // Post-HCRST DWC3 quirk & QSCRATCH IRQ mask restore (called by USBXHCI)
                                Store (0x00000000, GRXT)
                                Store (Or (And (GCTL, 0xFFFFCFFF), 0x00001005), GCTL)
                                Store (And (GU2P, 0xFFFFFEBF), GU2P)
                                Store (Or (GU3P, 0x08000400), GU3P)
                                Store (0x00000000, QIMK)
                                Store (QIST, Local0)
                                If (LNotEqual (Local0, Zero))
                                {
                                    Store (Local0, QIST)
                                }
                                Return (Zero)
                            }
                            Case (2)
                            {
                                Return (Zero)
                            }
                            Case (3)
                            {
                                Return (Zero)
                            }
                            Case (4)
                            {
                                Return (0x02)
                            }
                            Default
                            {
                                Return (Buffer () { 0x00 })
                            }
                        }
                    }

                    Return (Buffer () { 0x00 })
                }

                Method (PHYC, 0, Serialized)
                {
                    Return (Package () {})
                }
            }

            //
            // Child 1: USB Function / Device Controller
            //
            Device (UFN0)
            {
                Name (_ADR, One)
                Name (_CCA, Zero)
                Name (_S0W, 3)

                Name (_CRS, ResourceTemplate ()
                {
                    Interrupt (ResourceConsumer, Level, ActiveHigh, Shared, ,, )
                    {
                        0x000000A5
                    }
                })

                Device (RHUB)
                {
                    Name (_ADR, Zero)

                    Device (PRT1)
                    {
                        Name (_ADR, One)

                        Name (_UPC, Package ()
                        {
                            1,
                            9,
                            0,
                            0
                        })

                        Name (_PLD, Package ()
                        {
                            Buffer ()
                            {
                                0x82,
                                0x00, 0x00, 0x00,
                                0x00, 0x00, 0x00, 0x00,
                                0x69,
                                0x0C,
                                0x00, 0x00,
                                0x00, 0x00, 0x00, 0x00,
                                0xFF, 0xFF, 0xFF, 0xFF
                            }
                        })
                    }
                }

                Method (_STA, 0, NotSerialized)
                {
                    Return (0x0F)
                }
            }
        }
    }
}
