#!/usr/bin/env bash
# SPDX-License-Identifier: BSD-2-Clause-Patent
# Apply Xiaomi Pad 7 (uke) submodule patches and compile ukePkg ACPI tables.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
PATCH_DIR="${ROOT}/Resources/UkePatches"
ACPI_DIR="${ROOT}/Platforms/Xiaomi/ukePkg/Acpi"

echo "[uke] Applying Common/Mu (mu_plus) patch..."
git -C "${ROOT}/Common/Mu" apply --check --ignore-whitespace "${PATCH_DIR}/Common-Mu-uke.patch"
git -C "${ROOT}/Common/Mu" apply --ignore-whitespace "${PATCH_DIR}/Common-Mu-uke.patch"
cp "${PATCH_DIR}/UkeUfsSnapshot.c" "${PATCH_DIR}/UkeUfsSnapshot.h" "${ROOT}/Common/Mu/PcBdsPkg/MsBootPolicy/"

echo "[uke] Applying Mu_Basecore patch..."
git -C "${ROOT}/Mu_Basecore" apply --check --ignore-whitespace "${PATCH_DIR}/Mu-Basecore-uke.patch"
git -C "${ROOT}/Mu_Basecore" apply --ignore-whitespace "${PATCH_DIR}/Mu-Basecore-uke.patch"

echo "[uke] Compiling ukePkg ACPI ASL tables with iasl..."
for asl in UkeSsdtEmpty.asl UkeUfs.asl UkeUsb.asl UkeSensorHubRev57.asl UkePeripherals.asl UkeCpuCppc_amu.asl; do
    iasl -p "${ACPI_DIR}/${asl%.asl}" "${ACPI_DIR}/${asl}"
done

echo "[uke] Generating SM7675 PPTT.aml..."
python3 "${ACPI_DIR}/gen_pptt.py" -o "${ACPI_DIR}/PPTT.aml"

echo "[uke] Done. Place user-extracted Binaries/uke/ and Resources/DTBs/uke.dtb before running build_uefi.py -d uke."
