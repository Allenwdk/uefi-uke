#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-2-Clause-Patent
"""Generate and verify ACPI 6.4 PPTT (Rev 3) for Xiaomi Pad 7 (SM7675 / uke).

Topology (1 physical package, 8 cores matching MADT AcpiUid 0..7):
  - Shared L3 (4 MiB, 16-way, 64 B line) attached to PKG0
  - CPU0 + CPU1 (Cortex-A520 pair): shared L2 (256 KiB), private L1I/L1D (32 KiB each)
  - CPU2 (solo Cortex-A520): private L2 (128 KiB), private L1I/L1D (32 KiB each)
  - CPU3..CPU6 (4x Cortex-A720): private L2 (512 KiB), private L1I/L1D (64 KiB each)
  - CPU7 (1x Cortex-X4): private L2 (1024 KiB), private L1I/L1D (64 KiB each)
"""
from __future__ import annotations

import argparse
import os
import struct
import tempfile
from pathlib import Path

ACPI_DIR = Path(__file__).resolve().parent
CLUSTER_UID = 0x10  # UkeDsdt.asl, ACPI0010


def _validate_output_path(raw_path: str) -> Path:
    resolved = os.path.realpath(raw_path)
    allowed = [
        os.path.realpath(str(ACPI_DIR)),
        os.path.realpath(os.getcwd()),
        os.path.realpath(tempfile.gettempdir()),
    ]
    if not any(resolved == base or resolved.startswith(base + os.sep) for base in allowed):
        raise SystemExit(f"Output path {raw_path!r} is outside allowed workspace/temp directories")
    return Path(resolved)

DEFAULT_CACHE_CFG = {
    "a520_l1i_kb": 32,   "a520_l1i_ways": 4,  "a520_l1i_line": 64,
    "a520_l1d_kb": 32,   "a520_l1d_ways": 4,  "a520_l1d_line": 64,
    "a520_l2_pair_kb": 256, "a520_l2_pair_ways": 8, "a520_l2_pair_line": 64,
    "a520_l2_solo_kb": 128, "a520_l2_solo_ways": 8, "a520_l2_solo_line": 64,
    "a720_l1i_kb": 64,   "a720_l1i_ways": 4,  "a720_l1i_line": 64,
    "a720_l1d_kb": 64,   "a720_l1d_ways": 4,  "a720_l1d_line": 64,
    "a720_l2_kb":  512,  "a720_l2_ways":  8,  "a720_l2_line":  64,
    "x4_l1i_kb":   64,   "x4_l1i_ways":   4,  "x4_l1i_line":   64,
    "x4_l1d_kb":   64,   "x4_l1d_ways":   4,  "x4_l1d_line":   64,
    "x4_l2_kb":    1024, "x4_l2_ways":    8,  "x4_l2_line":    64,
    "l3_kb":       4096, "l3_ways":       16, "l3_line":       64,
}


def acpi_checksum(table: bytearray) -> bytes:
    struct.pack_into("<I", table, 4, len(table))
    table[9] = 0
    table[9] = (-sum(table)) & 0xFF
    return bytes(table)


def build_pptt(cfg: dict[str, int], *, clustered: bool) -> bytes:
    buf = bytearray(36)
    cache_id_seq = 1

    def add_cache(size_kb: int, ways: int, line_size: int, cache_type: int, next_level: int) -> int:
        nonlocal cache_id_seq
        off = len(buf)
        size_bytes = size_kb * 1024
        if size_bytes % (ways * line_size) != 0:
            raise ValueError(f"Cache geometry not divisible: {size_kb}KiB / ({ways} * {line_size})")
        num_sets = size_bytes // (ways * line_size)
        flags = 0xFF
        alloc_type = 0 if cache_type == 1 else 2
        attrs = (alloc_type & 0x3) | ((cache_type & 0x3) << 2)
        cid = cache_id_seq
        cache_id_seq += 1
        buf.extend(struct.pack(
            "<BBHIIIIBBHI",
            1, 28, 0, flags, next_level, size_bytes, num_sets, ways, attrs, line_size, cid,
        ))
        return off

    def add_proc(flags: int, parent: int, acpi_id: int, resources: list[int]) -> int:
        off = len(buf)
        length = 20 + 4 * len(resources)
        buf.extend(struct.pack("<BBHIIII", 0, length, 0, flags, parent, acpi_id, len(resources)))
        for r in resources:
            buf.extend(struct.pack("<I", r))
        return off

    l3_off = add_cache(cfg["l3_kb"], cfg["l3_ways"], cfg["l3_line"], 2, 0)
    # ACPI 6.4 5.2.29.1 requires a valid ID for a matching namespace
    # container. The shared A520 L2 node has no separate power domain.
    pkg0_off = add_proc(0x03 if clustered else 0x01, 0, CLUSTER_UID if clustered else 0, [l3_off])

    l2_pair_off = add_cache(cfg["a520_l2_pair_kb"], cfg["a520_l2_pair_ways"], cfg["a520_l2_pair_line"], 2, 0)
    a520_pair_off = add_proc(0x00, pkg0_off, 0, [l2_pair_off])

    for uid in (0, 1):
        l1i = add_cache(cfg["a520_l1i_kb"], cfg["a520_l1i_ways"], cfg["a520_l1i_line"], 1, 0)
        l1d = add_cache(cfg["a520_l1d_kb"], cfg["a520_l1d_ways"], cfg["a520_l1d_line"], 0, 0)
        add_proc(0x0A, a520_pair_off, uid, [l1i, l1d])

    l2_2 = add_cache(cfg["a520_l2_solo_kb"], cfg["a520_l2_solo_ways"], cfg["a520_l2_solo_line"], 2, 0)
    l1i_2 = add_cache(cfg["a520_l1i_kb"], cfg["a520_l1i_ways"], cfg["a520_l1i_line"], 1, l2_2)
    l1d_2 = add_cache(cfg["a520_l1d_kb"], cfg["a520_l1d_ways"], cfg["a520_l1d_line"], 0, l2_2)
    add_proc(0x0A, pkg0_off, 2, [l1i_2, l1d_2])

    for uid in (3, 4, 5, 6):
        l2 = add_cache(cfg["a720_l2_kb"], cfg["a720_l2_ways"], cfg["a720_l2_line"], 2, 0)
        l1i = add_cache(cfg["a720_l1i_kb"], cfg["a720_l1i_ways"], cfg["a720_l1i_line"], 1, l2)
        l1d = add_cache(cfg["a720_l1d_kb"], cfg["a720_l1d_ways"], cfg["a720_l1d_line"], 0, l2)
        add_proc(0x0A, pkg0_off, uid, [l1i, l1d])

    l2_7 = add_cache(cfg["x4_l2_kb"], cfg["x4_l2_ways"], cfg["x4_l2_line"], 2, 0)
    l1i_7 = add_cache(cfg["x4_l1i_kb"], cfg["x4_l1i_ways"], cfg["x4_l1i_line"], 1, l2_7)
    l1d_7 = add_cache(cfg["x4_l1d_kb"], cfg["x4_l1d_ways"], cfg["x4_l1d_line"], 0, l2_7)
    add_proc(0x0A, pkg0_off, 7, [l1i_7, l1d_7])

    struct.pack_into(
        "<4sIBB6s8sI4sI",
        buf, 0,
        b"PPTT", len(buf), 3, 0, b"UKEWOA", b"SM7675  ", 1, b"UKE ", 1,
    )
    return acpi_checksum(buf)


def verify_pptt(pptt: bytes, *, clustered: bool) -> None:
    if pptt[:4] != b"PPTT" or sum(pptt) % 256 != 0:
        raise ValueError("Invalid PPTT signature or checksum")
    length, rev = struct.unpack_from("<IB", pptt, 4)
    if length != len(pptt) or rev != 3:
        raise ValueError(f"Unexpected PPTT length/rev: {length}/{rev}")

    leaves = []
    containers = []
    offset = 36
    while offset < length:
        kind, size = struct.unpack_from("<BB", pptt, offset)
        if size < 4 or offset + size > length:
            raise ValueError(f"Invalid PPTT structure size {size} at {offset}")
        if kind == 0:
            flags, parent, uid = struct.unpack_from("<III", pptt, offset + 4)
            if flags & 0x02:  # ACPI Processor ID valid
                if flags & 0x08:
                    leaves.append(uid)
                else:
                    containers.append((parent, uid))
        offset += size
    if leaves != list(range(8)) or containers != ([(0, CLUSTER_UID)] if clustered else []):
        raise ValueError(f"Invalid PPTT processor IDs: {leaves}, containers: {containers}")


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("-o", "--out", default=str(ACPI_DIR / "PPTT.aml"))
    ap.add_argument("--lpi-stage", type=int, choices=range(5), default=1)
    args = ap.parse_args()
    clustered = args.lpi_stage >= 3
    data = build_pptt(DEFAULT_CACHE_CFG, clustered=clustered)
    verify_pptt(data, clustered=clustered)
    out = _validate_output_path(args.out)
    out.write_bytes(data)
    print(f"Wrote {out} ({len(data)} bytes)")


if __name__ == "__main__":
    main()
