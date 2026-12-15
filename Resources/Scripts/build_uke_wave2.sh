#!/usr/bin/env bash
# SPDX-License-Identifier: BSD-2-Clause-Patent
set -euo pipefail

if [[ $# != 3 ]]; then
  printf 'Usage: %s <local-input-checkout> <host-tools> <output-directory>\n' "$0" >&2
  exit 2
fi

UKE_LPI_STAGE="${UKE_LPI_STAGE-1}"
if [[ ! "$UKE_LPI_STAGE" =~ ^[0-4]$ ]]; then
  printf 'UKE_LPI_STAGE must be a single digit from 0 to 4\n' >&2
  exit 2
fi

root="$(git -C "$(dirname "$0")" rev-parse --show-toplevel)"
inputs="$(realpath -- "$1")"
host="$(realpath -- "$2")"
out="$(mkdir -p -- "$3" && realpath -- "$3")"
base_tools="$host/uefi-basetools-cfb9372/BaseTools"
pkg=Platforms/Xiaomi/ukePkg
build_id=uke-muxyang-9d18f38-resetfix-rel
base_revision=9d18f3827a4b0d48da734f08f5129699e94d2847
revision="$(git -C "$root" rev-parse HEAD)"
# The archive and EDK II objects can exceed the host's /tmp quota.
scratch="${TMPDIR:-$root/Build}"
mkdir -p -- "$scratch"
work="$(mktemp -d "$(realpath -- "$scratch")/uke-wave2-build.XXXXXXXX")"
trap 'rm -rf -- "$work"' EXIT

export TMPDIR="$work"
export LC_ALL=C PYTHONHASHSEED=0
export SOURCE_DATE_EPOCH="$(git -C "$root" show -s --format=%ct "$base_revision")"
export PATH="$host/usr/bin:$base_tools/BinWrappers/PosixLike:$base_tools/Source/C/bin:$PATH"
export WORKSPACE="$work" EDK_TOOLS_PATH="$base_tools" CONF_PATH="$work/Conf"
export PYTHON_COMMAND=python3 CLANG_BIN=/usr/bin/
export PYTHONPYCACHEPREFIX="$work/.python-cache"
export PACKAGES_PATH="$work:$work/Platforms/Xiaomi:$work/Common/Mu:$work/Common/Mu_OEM_Sample:$work/Mu_Basecore:$work/Silicon/Qualcomm:$work/Silicon/Silicium:$work/Silicium-ACPI:$work/Silicium-ACPI/Platforms/Xiaomi:$work/Silicium-ACPI/SoCs/Qualcomm"

archive_dependencies() {
  local checkout="$1" tree="$2" revision="$3" destination="$4"
  local entry metadata path mode type commit
  git -C "$tree" ls-tree -r -z "$revision" > "$destination/.gitlinks"
  while IFS= read -r -d '' entry; do
    metadata="${entry%%$'\t'*}"
    path="${entry#*$'\t'}"
    read -r mode type commit <<< "$metadata"
    [[ "$type" == commit ]] || continue
    case "$path" in
      Binaries|BaseTools/Source/C/BrotliCompress/brotli|UnitTestFrameworkPkg/*) continue ;;
    esac
    mkdir -p "$destination/$path"
    git -C "$checkout/$path" archive "$commit" | tar -x -C "$destination/$path"
    if [[ "$path" == Mu_Basecore ]]; then
      archive_dependencies "$checkout/$path" "$checkout/$path" "$commit" "$destination/$path"
    fi
  done < "$destination/.gitlinks"
  rm -- "$destination/.gitlinks"
}

cd "$work"
git -C "$root" archive "$revision" | tar -x
archive_dependencies "$inputs" "$root" "$revision" "$work"
mkdir -p Binaries
ln -s "$inputs/Binaries/uke" Binaries/uke
cp "$inputs/Resources/DTBs/uke.dtb" Resources/DTBs/uke.dtb

printf '%s  %s\n' ee586a7fff0a9c2a5b30850505fec27d3e0005db49f9b6466e8a80823906f5e2 Resources/DTBs/uke.dtb | sha256sum -c
git -C Common/Mu apply --whitespace=nowarn "$work/Resources/Patches/UkeWave2/mu-boot-policy.patch"
git -C Mu_Basecore apply --whitespace=nowarn "$work/Resources/Patches/UkeWave2/mu-basecore-platform.patch"

mkdir "$CONF_PATH"
cp "$base_tools/Conf/target.template" "$CONF_PATH/target.txt"
cp "$base_tools/Conf/build_rule.template" "$CONF_PATH/build_rule.txt"
sed '/^DEFINE CLANGPDB_ALL_CC_FLAGS /s/ -fno-stack-protector/ -Wno-error=unused-but-set-variable -fno-stack-protector/' \
  "$base_tools/Conf/tools_def.template" > "$CONF_PATH/tools_def.txt"

{
  printf 'Source revision: %s\n' "$revision"
  printf 'SOURCE_DATE_EPOCH=%s\n' "$SOURCE_DATE_EPOCH"
  printf 'UKE_LPI_STAGE=%s\n' "$UKE_LPI_STAGE"
  if (( UKE_LPI_STAGE >= 3 )); then
    printf 'Cluster topology requires a PEP that accepts \\_SB.CLUS.CPUn BIOS paths.\n'
  fi
  for asl in "$pkg"/Acpi/Uke*.asl; do
    source_asl="$asl"
    case "$asl" in
      */UkeDsdt.asl|*/UkeCpuCppc_amu.asl)
        # iASL -D defines symbols without values. Use Clang for numeric stages.
        source_asl="$work/${asl##*/}"
        clang -E -P -x c -DUKE_LPI_STAGE="$UKE_LPI_STAGE" "$asl" -o "$source_asl"
        ;;
    esac
    "$host/usr/bin/iasl" -we -p "${asl%.asl}" "$source_asl"
  done
  python3 "$pkg/Acpi/gen_pptt.py" --lpi-stage "$UKE_LPI_STAGE"
  python3 "$pkg/Acpi/gen_gtdt.py"
  sha256sum "$pkg/Acpi/"*.aml
} 2>&1 | tee "$out/uefi-build.log"

{
  clang --version
  lld-link --version
  build -p "$pkg/uke.dsc" -a AARCH64 -b RELEASE -t CLANGPDB -n "${UKE_BUILD_JOBS:-12}" \
    -D FD_BASE=0xd6500000 -D FD_SIZE=0x300000 -D FD_BLOCKS=768 \
    -D ENABLE_SECUREBOOT=0 -D DEVICE_MODEL=uke -D MEMORY_PROTECTION=TRUE -D SHIP_MODE=FALSE \
    -D "BUILDID_STRING=$build_id"
} >> "$out/uefi-build.log" 2>&1

fd=Build/ukePkg/RELEASE_CLANGPDB/FV/SILICIUM_UEFI.fd
make -C BootShim REQUIRES_KERNEL_HEADER=1 FD_BASE=0xd6500000 FD_SIZE=0x300000
printf '%s  %s\n' 591be21f4cdfaaec9cc6e479335f30d56017aeb68574cba0c54ade67ca0ef020 BootShim/BootShim.bin | sha256sum -c
cat BootShim/BootShim.bin "$fd" | gzip -n -6 > kernel
cat Resources/DTBs/uke.dtb >> kernel

image=UEFI-uke-wave2-usbc.img
python3 Resources/Scripts/mkbootimg.py --kernel kernel --ramdisk Resources/ramdisk --header_version 4 -o "$image"
cp "$fd" "$out/uefi.fd"
cp "$image" "$out/"
tables=(UkeDsdt.aml UkeSsdtEmpty.aml UkePeripherals.aml UkeUsb.aml UkeUfs.aml UkeCpuCppc_amu.aml PPTT.aml UkeGtdt.aml)
for table in "${tables[@]}"; do
  cp "$pkg/Acpi/$table" "$out/"
done
(cd "$out" && sha256sum uefi.fd "$image" "${tables[@]}" > SHA256SUMS)
