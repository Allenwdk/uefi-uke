#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-2-Clause-Patent
"""Generate ACPI GTDT (Rev 2) for Xiaomi Pad 7 (SM7675 / cliffs / uke).

Matches Qualcomm Kailua (SM8550) / Waipio / Lahaina Windows GTDT by setting
Always-On (bit 2, 0x04) on the four per-CPU Generic Timer interrupt flags
while preserving SM7675 uke.dtb GSIVs (0x1D, 0x1E, 0x1B, 0x1C) and the
memory-mapped QTimer GT Block at 0x17420000 / Frame 0 0x17421000 (GSIV 0x28/0x26).
"""
from __future__ import annotations

import struct
from pathlib import Path

ACPI_DIR = Path(__file__).resolve().parent


def acpi_checksum(table: bytearray) -> bytes:
    struct.pack_into("<I", table, 4, len(table))
    table[9] = 0
    table[9] = (-sum(table)) & 0xFF
    return bytes(table)


def build_gtdt() -> bytes:
    # 36-byte ACPI SDT header + 60-byte GTDT Rev 2 fixed body = 96 (0x60) bytes
    # + 60-byte GT Block (20-byte header + 40-byte Frame 0) = 156 (0x9C) bytes.
    always_on = 0x00000004  # Level-triggered, active-high, Always-On capable
    header = struct.pack(
        "<4sIBB6s8sI4sI",
        b"GTDT",
        0,                  # length patched by acpi_checksum
        2,                  # Revision 2
        0,                  # checksum patched by acpi_checksum
        b"UKEWOA",          # OEM ID
        b"SM7675  ",        # OEM Table ID
        1,                  # OEM Revision
        b"UKE ",            # Creator ID
        1,                  # Creator Revision
    )
    body = struct.pack(
        "<QI"               # CntControlBasePhysicalAddress, Reserved
        "II"                # Secure EL1 GSIV (0x1D), Flags
        "II"                # Non-Secure EL1 GSIV (0x1E), Flags
        "II"                # Virtual Timer GSIV (0x1B), Flags
        "II"                # Non-Secure EL2 GSIV (0x1C), Flags
        "Q"                 # CntReadBasePhysicalAddress
        "II",               # PlatformTimerCount, PlatformTimerOffset
        0xFFFFFFFFFFFFFFFF,
        0,
        0x1D, always_on,
        0x1E, always_on,
        0x1B, always_on,
        0x1C, always_on,
        0xFFFFFFFFFFFFFFFF,
        1,
        0x60,
    )
    gt_block_hdr = struct.pack(
        "<BHBQII",
        0,                  # Subtable Type: GT Block
        0x3C,               # Length: 60 bytes
        0,                  # Reserved
        0x17420000,         # GT Block Physical Address (CNTCTLBase)
        1,                  # GT Block Timer Count
        0x14,               # GT Block Timer Offset (20 bytes)
    )
    gt_frame0 = struct.pack(
        "<B3sQQIIIII",
        0,                  # Frame Number 0
        b"\x00\x00\x00",    # Reserved
        0x17421000,         # CNTBase0
        0x17422000,         # CNTEL0Base0
        0x28,               # Physical Timer GSIV (SPI 8)
        0,                  # Physical Timer Flags
        0x26,               # Virtual Timer GSIV (SPI 6)
        0,                  # Virtual Timer Flags
        0x00000002,         # Common Flags: Non-Secure, Always-On
    )
    raw = bytearray(header + body + gt_block_hdr + gt_frame0)
    assert len(raw) == 0x9C, f"Unexpected GTDT size {len(raw)}"
    return acpi_checksum(raw)


def main() -> None:
    out = ACPI_DIR / "UkeGtdt.aml"
    data = build_gtdt()
    out.write_bytes(data)
    print(f"Wrote {out} ({len(data)} bytes)")


if __name__ == "__main__":
    main()
