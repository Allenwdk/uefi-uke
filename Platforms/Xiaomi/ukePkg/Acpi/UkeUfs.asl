// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// UkeUfs.asl
// Verified SM7675 UFS host controller SSDT for Xiaomi Pad 7 (xiaomi-uke).
// Hardware evidence (uke-cliffs7-board.dts ufshc@1d84000):
//   - MMIO: 0x01D84000, size 0x00003000
//   - IRQ : GIC_SPI 0x109 level-high -> GSI 0x109 + 32 = 0x129 (297)
//   - DMA : dma-coherent -> _CCA = 1
// Matches BOTH inbox storufs.sys (PCI\CC_010901 / _CLS) and clean-room uke_ufs.sys (ACPI\UKE0001).
//
DefinitionBlock ("UkeUfs.aml", "SSDT", 2, "XIAOMI", "UKEUFS", 1)
{
    Scope (\_SB)
    {
        Device (UFS0)
        {
            Name (_HID, "UKE0001")
            Name (_CID, "PCI\\CC_010901")
            Name (_CLS, Package (3) { 0x01, 0x09, 0x01 })
            Name (_UID, Zero)
            Name (_CCA, One)

            Method (_STA, 0, NotSerialized)
            {
                Return (0x0F)
            }

            Name (_CRS, ResourceTemplate ()
            {
                Memory32Fixed (ReadWrite, 0x01D84000, 0x00003000)
                Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive)
                {
                    0x00000129
                }
            })
        }
    }
}
