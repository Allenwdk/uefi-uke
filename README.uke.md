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
  - `Acpi/`: ASL sources (`UkeUfs.asl`, `UkeUsb.asl`, `UkePeripherals.asl`, `UkeSensorHubRev57.asl`, `UkeCpuCppc_amu.asl`, `UkeSsdtEmpty.asl`) and `gen_pptt.py` (SM7675 1x8 CPU + L1/L2/L3 ACPI 6.4 PPTT Rev 3 generator)
- `Resources/Configs/uke.toml`: Android boot image v4 / UEFI FD config (`0xD6500000`, 3 MiB)
- Core `Mu-Silicium` updates:
  - `SmBiosTableDxe/TableDefinitions.h`: SMBIOS Type 3 Detachable chassis (`0x20`) and Type 4 processor status (`0x41`, `2800 MHz` fallback)
  - `PlatformBootManager.c`, `BootManager.c`, `MsBootOptionsLib.c`, `RamManager.c`
- `Resources/UkePatches/`:
  - `Common-Mu-uke.patch` + `UkeUfsSnapshot.{c,h}` for `Common/Mu` (`microsoft/mu_plus`)
  - `Mu-Basecore-uke.patch` for `Mu_Basecore` (`microsoft/mu_basecore`)
  - `Mu-Basecore-diag-reset-halt.patch` (optional debug halt patch; not applied by default)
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

## Licensing

- Upstream `Mu-Silicium` framework: **BSD-2-Clause** — see [LICENSE](LICENSE).
- EDK II / Project Mu / `Platforms/Xiaomi/ukePkg/` / `Resources/UkePatches/`: **BSD-2-Clause-Patent** (preserving all upstream copyright and SPDX notices).

---

## 中文说明

本仓库基于 [Project-Silicium/Mu-Silicium](https://github.com/Project-Silicium/Mu-Silicium) `v3.8`（`f15cc43`）fork，提供 Xiaomi Pad 7（`uke`，SM7675）的 UEFI 平台包、自定义 USB/Pogo 上电 DXE、完整 ACPI ASL 源码、SM7675 PPTT 生成器及子模块源码补丁。

- **许可证边界**：主框架沿用上游 `BSD-2-Clause`（见 [LICENSE](LICENSE)），`ukePkg` / ACPI / DXE / 子模块补丁采用与 EDK II / Project Mu 一致的 `BSD-2-Clause-Patent`。
- **不含专有二进制**：本仓库严格不分发高通/小米专有 DXE（`Binaries/uke/`）及原厂 `Resources/DTBs/uke.dtb`，请按上方步骤从自有设备固件提取后本地编译。
- **配套仓库**：内核驱动见 [MuxYang/uke-woa-repository](https://github.com/MuxYang/uke-woa-repository)（MIT），用户态工具见 [MuxYang/uke-woa-tools](https://github.com/MuxYang/uke-woa-tools)（MIT）。
