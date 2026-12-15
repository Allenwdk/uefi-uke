# Mu-Silicium for Xiaomi Pad 7 (`uke`, Qualcomm SM7675)

Fork of [Project-Silicium/Mu-Silicium](https://github.com/Project-Silicium/Mu-Silicium) (based on `v3.8` / `f15cc43`) with clean-room source support for the Xiaomi Pad 7 (`uke`, SM7675 / `cliffs`).

## Related Repositories

- Windows ARM64 kernel drivers (MIT + GPL-3.0 offline THP): [MuxYang/uke-woa-repository](https://github.com/MuxYang/uke-woa-repository)
- Native ARM64 user-mode companion tools (`UkePadHub`, `UkeAutoRotate`, MIT): [MuxYang/uke-woa-tools](https://github.com/MuxYang/uke-woa-tools)

## What Is Included (100% Source-Only)

- `Platforms/Xiaomi/ukePkg/`:
  - `uke.dsc`, `uke.fdf`, `uke.dec`, `DeviceBuild.py`, `Include/{APRIORI,DXE,ACPI,RAW}.inc`
  - `Library/ConfigurationMapLib/`, `Library/MemoryMapLib/` (SM7675 DDR & no-map carveouts)
  - `Drivers/UkeUsbHostDxe/`: clean-room USB Type-C Host bring-up & Pogo power DXE (`ldob22`/`ldob23`, USB PHY/eUSB2 repeater rails, apps_smmu SID `0x40`, QMP PHY init)
  - `Acpi/` contains the Pad 7 DSDT, peripheral and CPPC SSDTs, and `gen_pptt.py` for the ACPI 6.4 processor and cache topology.
- `Resources/Configs/uke.toml`: Android boot image v4 / UEFI FD config (`0xD6500000`, 3 MiB)
- Core `Mu-Silicium` updates:
  - `SmBiosTableDxe/TableDefinitions.h`: SMBIOS Type 3 Detachable chassis (`0x20`) and Type 4 processor status (`0x41`, `2800 MHz` fallback)
  - `PlatformBootManager.c`, `BootManager.c`, `MsBootOptionsLib.c`, `RamManager.c`
- `Resources/UkePatches/`:
  - `Common-Mu-uke.patch` + `UkeUfsSnapshot.{c,h}` for `Common/Mu` (`microsoft/mu_plus`)
  - `Basecore-uke.patch` for `Mu_Basecore` (`microsoft/mu_basecore`)
  - `Basecore-diag-reset-halt.patch` (optional debug halt patch; not applied by default)
  - `apply_uke_patches.sh`: applies submodule patches and builds `.aml` tables via `iasl` + `gen_pptt.py`

## Proprietary Binaries Strictly Excluded

Per the repository's open-source licensing boundary, **no proprietary Qualcomm or Xiaomi binary blobs are distributed in this repository**:

- `Binaries/uke/` (Qualcomm XBL/UEFI DXE `.efi`/`.depex` binaries and `XhciDxe` / `XhciPciEmulationDxe`) must be extracted from the user's own Xiaomi Pad 7 stock `xbl.elf` / UEFI firmware (or upstream `Project-Silicium/Device-Binaries` where applicable).
- `Resources/DTBs/uke.dtb` must be extracted from the user's own stock Xiaomi Pad 7 `boot` / `vendor_boot` image.
- Prebuilt `.aml`, `.efi`, and `.img` artifacts are excluded.

## Build Outline (Linux Host)

```bash
git clone --recursive -b uke https://github.com/MuxYang/Mu-Silicium-uke.git
cd Mu-Silicium-uke

# 1. Apply uke submodule patches and compile ACPI ASL + PPTT tables (requires acpica-tools / iasl)
bash Resources/UkePatches/apply_uke_patches.sh

# 2. Populate user-extracted proprietary blobs locally:
#    - Binaries/uke/
#    - Resources/DTBs/uke.dtb

# 3. Build UEFI image
python3 build_uefi.py -d uke -r DEBUG
```

## Modern Standby bring-up

`Resources/Scripts/build_uke_wave2.sh` builds committed HEAD. Set `UKE_LPI_STAGE` to one digit, 0 through 4. Each stage adds to the preceding one. Use separate output directories to keep the image, AML, checksums and `uefi-build.log` together.

| Stage | Additional idle state | CPU namespace |
|---|---|---|
| 0 | WFI only (`0xFFFFFFFF`) | `\_SB.CPU0` through `CPU7` |
| 1 (default) | Core pc (`0x40000003`) | Flat |
| 2 | Core rail-pc (`0x40000004`) | Flat |
| 3 | Cluster l3-off (`0x41000044`) | `\_SB.CLUS.CPU0` through `CPU7` |
| 4 | cx-ret (`0x41001344`), llcc-off (`0x4100B344`) | Clustered |

**Stage 1 already allows context loss.** Before moving deeper, verify eight PEP registrations, timer wake, power-button wake and repeated resume at the current depth. The Palawan FADT selects PSCI over SMC and the GTDT lists an always-on frame at `0x17421000`. Firmware tables alone cannot establish that Windows has armed a broadcast timer or a PDC source.

**Stages 3 and 4 require a cluster-aware PEP.** The BSP at `cb991207` matches flat BIOS paths and Qualcomm processor instance IDs. The [companion patch](Resources/UkePatches/uke-ppm-pep-cluster.patch) adds exact clustered paths and per-UID `ACPI\ACPI0007` instances to the BSP parser and tests. It is separate from the UEFI build. The DSDT and PPTT use container UID 16 and retain MADT processor UIDs 0–7.

The platform-wide `_OSC` acknowledges requested CPPC, CPPC2, platform-coordinated LPI and flexible CPPC address spaces (bits 5, 6, 7 and 14). The inspected ARM64 ACPI.sys (PE timestamp `E2285079`, checksum `CE8EA`) starts with `AcpiRootFeaturesSupported = 0x022DDE75`, which includes neither bit 7 nor bit 8. The tables keep `_LPI` visible independently. FxPPM's `DecodeArmIdleState` checks for FFH width 32, offset 0 and access size 3. Core context loss includes the local timer. Only rail-pc enables the parent, whose full register entry replaces the child PSCI parameter. See [ACPI 6.4 §§5.2.29, 6.2.11 and 8.4.4](https://uefi.org/sites/default/files/resources/ACPI_Spec_6_4_Jan22.pdf) and [Arm DEN0048C §3.1 and Appendix A](https://documentation-service.arm.com/static/63342b3bda191e7fe057d050).

### Wake resources

- SPMI resource 5 is PDC pin 1 (GSIV `0x201`). `_S0W = 0` limits wake to D0, when the arbiter can service PON. D3 wake has no verified restore path. The RTC shares the line, but the current RTC driver only reads alarm status.
- KBD0 resource 1 remains the rising-edge interrupt on GPIO 116. The GPIO driver preserves an existing wake route. TLMM summary SPI `0xD0` (GSIV `0xF0`) is separate from per-pin PDC routing. Hall GPIOs 99 and 100 remain read-only because the ADSP owns their interrupts. Lid wake needs an ADSP event path.
- USBP resources 0 and 1 remain I²C and reset GPIO. Resources 2, 3 and 4 are DP, DM and SS wake IRQs respectively. The current PHY driver skips non-connection descriptors and needs interrupt handling to arm these lines. USB0 and UFN0 each retain a single shared IRQ at `0xA5`.

See [Windows ACPI device wake and power policy](https://learn.microsoft.com/en-us/windows-hardware/drivers/bringup/device-power-management).

## Licensing

- Upstream `Mu-Silicium` framework: **BSD-2-Clause** — see [LICENSE](LICENSE).
- EDK II / Project Mu / `Platforms/Xiaomi/ukePkg/` / `Resources/UkePatches/`: **BSD-2-Clause-Patent** (preserving all upstream copyright and SPDX notices).

---

## 中文说明

本仓库基于 [Project-Silicium/Mu-Silicium](https://github.com/Project-Silicium/Mu-Silicium) `v3.8`（`f15cc43`）fork，提供 Xiaomi Pad 7（`uke`，SM7675）的 UEFI 平台包、自定义 USB/Pogo 上电 DXE、完整 ACPI ASL 源码、SM7675 PPTT 生成器及子模块源码补丁。

- **许可证边界**：主框架沿用上游 `BSD-2-Clause`（见 [LICENSE](LICENSE)），`ukePkg` / ACPI / DXE / 子模块补丁采用与 EDK II / Project Mu 一致的 `BSD-2-Clause-Patent`。
- **不含专有二进制**：本仓库严格不分发高通/小米专有 DXE（`Binaries/uke/`）及原厂 `Resources/DTBs/uke.dtb`，请按上方步骤从自有设备固件提取后本地编译。
- **配套仓库**：内核驱动见 [MuxYang/uke-woa-repository](https://github.com/MuxYang/uke-woa-repository)（MIT），用户态工具见 [MuxYang/uke-woa-tools](https://github.com/MuxYang/uke-woa-tools)（MIT）。
