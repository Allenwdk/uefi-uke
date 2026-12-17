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
git -C "${ROOT}/Mu_Basecore" apply --check --ignore-whitespace "${PATCH_DIR}/Basecore-uke.patch"
git -C "${ROOT}/Mu_Basecore" apply --ignore-whitespace "${PATCH_DIR}/Basecore-uke.patch"

UKE_LPI_STAGE="${UKE_LPI_STAGE:-1}"
if [[ ! "${UKE_LPI_STAGE}" =~ ^[0-4]$ ]]; then
    echo "[uke] ERROR: UKE_LPI_STAGE must be a single digit from 0 to 4" >&2
    exit 2
fi

TMP_ACPI="$(mktemp -d)"
trap 'rm -rf "${TMP_ACPI}"' EXIT

echo "[uke] Compiling ukePkg ACPI ASL tables with iasl (UKE_LPI_STAGE=${UKE_LPI_STAGE})..."
for asl in "${ACPI_DIR}"/Uke*.asl; do
    src="${asl}"
    case "${asl}" in
        */UkeDsdt.asl|*/UkeCpuCppc_amu.asl)
            src="${TMP_ACPI}/${asl##*/}"
            cpp -P -DUKE_LPI_STAGE="${UKE_LPI_STAGE}" "${asl}" "${src}"
            ;;
    esac
    iasl -we -p "${asl%.asl}" "${src}"
done

echo "[uke] Generating SM7675 PPTT.aml (UKE_LPI_STAGE=${UKE_LPI_STAGE}) and UkeGtdt.aml..."
python3 "${ACPI_DIR}/gen_pptt.py" --lpi-stage "${UKE_LPI_STAGE}" -o "${ACPI_DIR}/PPTT.aml"
python3 "${ACPI_DIR}/gen_gtdt.py"

echo "[uke] Done. Place user-extracted Binaries/uke/ and Resources/DTBs/uke.dtb before running build_uefi.py -d uke."
