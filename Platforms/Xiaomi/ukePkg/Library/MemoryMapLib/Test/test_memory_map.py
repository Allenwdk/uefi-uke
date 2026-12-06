#!/usr/bin/env python3
"""Host qualification of UkePrepareMemoryMap() R1 ("Kernel" 0xA8000000+256 MiB reclaim)."""
from pathlib import Path
import ctypes
import struct
import subprocess
import tempfile

MM_DIR = Path(__file__).resolve().parent.parent


def build_fdt(memory_ranges, reserved_nodes, memreserve, initrd_start, initrd_end, mpss_disabled=True):
    """Build a valid v17 FDT matching sheng 8 GiB layout."""
    strings = bytearray()
    str_off = {}

    def add_str(s):
        if s not in str_off:
            str_off[s] = len(strings)
            strings.extend(s.encode('ascii') + b'\x00')
        return str_off[s]

    dt = bytearray()

    def begin_node(name):
        dt.extend(struct.pack('>I', 1))
        raw = name.encode('ascii') + b'\x00'
        dt.extend(raw)
        while len(dt) % 4:
            dt.append(0)

    def end_node():
        dt.extend(struct.pack('>I', 2))

    def prop(name, val):
        dt.extend(struct.pack('>III', 3, len(val), add_str(name)))
        dt.extend(val)
        while len(dt) % 4:
            dt.append(0)

    begin_node('')
    prop('#address-cells', struct.pack('>I', 2))
    prop('#size-cells', struct.pack('>I', 2))

    begin_node('memory')
    prop('device_type', b'memory\x00')
    prop('ddr_size', struct.pack('>I', 12))
    reg = b''.join(struct.pack('>QQ', base, size) for base, size in memory_ranges)
    prop('reg', reg)
    end_node()

    begin_node('chosen')
    prop('linux,initrd-start', struct.pack('>Q', initrd_start))
    prop('linux,initrd-end', struct.pack('>Q', initrd_end))
    end_node()

    begin_node('reserved-memory')
    prop('#address-cells', struct.pack('>I', 2))
    prop('#size-cells', struct.pack('>I', 2))
    for name, ranges, status in reserved_nodes:
        begin_node(name)
        if ranges:
            prop('reg', b''.join(struct.pack('>QQ', b, s) for b, s in ranges))
        if status is not None:
            prop('status', status.encode('ascii') + b'\x00')
        end_node()
    if mpss_disabled:
        begin_node('mpss_region@89800000')
        prop('reg', struct.pack('>QQ', 0x89800000, 0x10800000))
        prop('status', b'disabled\x00')
        end_node()
    end_node()

    end_node()
    dt.extend(struct.pack('>I', 9))  # FDT_END

    rsv = b''.join(struct.pack('>QQ', b, s) for b, s in memreserve) + struct.pack('>QQ', 0, 0)
    off_rsv = 40
    off_struct = off_rsv + len(rsv)
    off_strings = off_struct + len(dt)
    total = off_strings + len(strings)
    hdr = struct.pack('>IIIIIIIIII', 0xD00DFEED, total, off_struct, off_strings, off_rsv,
                      17, 16, 0, len(strings), len(dt))
    return hdr + rsv + dt + strings


class Descriptor(ctypes.Structure):
    _fields_ = [
        ('Name', ctypes.c_char * 32),
        ('Address', ctypes.c_uint64),
        ('Length', ctypes.c_uint64),
        ('HobOption', ctypes.c_uint32),
        ('ResourceType', ctypes.c_uint32),
        ('ResourceAttribute', ctypes.c_uint32),
        ('MemoryType', ctypes.c_uint32),
        ('ArmAttributes', ctypes.c_uint32),
    ]


NO_HOB, ADD_MEM, ADD_DEV, HOB_ONLY = 0, 1, 2, 3
SYS_MEM, MEM_RES, MMAP_IO = 0, 1, 2
RESERV, BS_DATA, RT_DATA, CONV, MMIO = 0, 4, 6, 7, 11


def compile_host(work: Path):
    inc = work / 'Library'
    inc.mkdir(parents=True)
    (work / 'Base.h').write_text('#pragma once\n')
    (inc / 'MemoryMapLib.h').write_text(r'''
#pragma once
#include <stdint.h>
#include <stddef.h>
typedef uint8_t UINT8; typedef uint16_t UINT16; typedef uint32_t UINT32; typedef uint64_t UINT64;
typedef int32_t INT32; typedef size_t UINTN; typedef char CHAR8; typedef int BOOLEAN;
typedef void VOID; typedef uint64_t EFI_PHYSICAL_ADDRESS;
#define STATIC static
#define CONST const
#define IN
#define OUT
#define TRUE 1
#define FALSE 0
#define MAX_UINT64 UINT64_MAX
#define SIZE_4MB (4U * 1024U * 1024U)
#define ARRAY_SIZE(a) (sizeof(a) / sizeof((a)[0]))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX_ARM_MEMORY_REGION_DESCRIPTOR_COUNT 128
#define MAX_MEMORY_REGION_NAME_LENGTH 32
typedef enum { NoHob = 0, AddMem = 1, AddDev = 2, HobOnlyNoCacheSetting = 3 } EFI_MEMORY_HOB_OPTION;
typedef enum { SYS_MEM = 0, MEM_RES = 1, MMAP_IO = 2 } EFI_RESOURCE_TYPE;
typedef uint32_t EFI_RESOURCE_ATTRIBUTE_TYPE;
typedef enum { Reserv = 0, BsData = 4, RtData = 6, Conv = 7, MmIO = 11 } EFI_MEMORY_TYPE;
typedef uint32_t ARM_MEMORY_REGION_ATTRIBUTES;
#define SYS_MEM_CAP 1U
#define UNCACHEABLE 2U
#define INITIALIZED 4U
#define WRITE_BACK 1U
#define WRITE_BACK_XN 2U
#define WRITE_THROUGH_XN 3U
#define UNCACHED_UNBUFFERED_XN 4U
#define NS_DEVICE 5U
typedef struct {
  CHAR8 Name[MAX_MEMORY_REGION_NAME_LENGTH];
  EFI_PHYSICAL_ADDRESS Address;
  UINT64 Length;
  EFI_MEMORY_HOB_OPTION HobOption;
  EFI_RESOURCE_TYPE ResourceType;
  EFI_RESOURCE_ATTRIBUTE_TYPE ResourceAttribute;
  EFI_MEMORY_TYPE MemoryType;
  ARM_MEMORY_REGION_ATTRIBUTES ArmAttributes;
} EFI_MEMORY_REGION_DESCRIPTOR;
VOID GetMemoryMap(OUT EFI_MEMORY_REGION_DESCRIPTOR **MemoryDescriptor, OUT UINT8 *MemoryDescriptorCount);
''')
    (inc / 'BaseLib.h').write_text(r'''
#pragma once
#include <string.h>
static inline int AsciiStrCmp(const char *a, const char *b) { return strcmp(a, b); }
static inline uint32_t ReadUnaligned32(const void *p) { uint32_t v; memcpy(&v, p, 4); return v; }
static inline uint64_t ReadUnaligned64(const void *p) { uint64_t v; memcpy(&v, p, 8); return v; }
''')
    (inc / 'BaseMemoryLib.h').write_text(r'''
#pragma once
#include <string.h>
static inline void *CopyMem(void *d, const void *s, size_t n) { return memcpy(d, s, n); }
static inline int CompareMem(const void *a, const void *b, size_t n) { return memcmp(a, b, n); }
''')
    (inc / 'FdtLib.h').write_text(r'''
#pragma once
#include <stdint.h>
#include <string.h>
static inline uint32_t Fdt32ToCpu(uint32_t v) { return __builtin_bswap32(v); }
static inline uint64_t Fdt64ToCpu(uint64_t v) { return __builtin_bswap64(v); }
static inline uint32_t fdt_u32(const uint8_t *p) { uint32_t v; memcpy(&v, p, 4); return __builtin_bswap32(v); }
static inline int32_t FdtCheckHeader(const void *fdt) {
  const uint8_t *b = (const uint8_t *)fdt;
  return (fdt && fdt_u32(b) == 0xD00DFEED && fdt_u32(b + 4) >= 40) ? 0 : -1;
}
static inline uint32_t FdtTotalSize(const void *fdt) { return fdt_u32((const uint8_t *)fdt + 4); }
static inline int32_t FdtNextNode(const void *fdt, int32_t off, int32_t *depth) {
  const uint8_t *b = (const uint8_t *)fdt;
  uint32_t so = fdt_u32(b + 8), ss = fdt_u32(b + 36);
  const uint8_t *st = b + so;
  uint32_t pos = (uint32_t)off;
  if (pos >= ss) return -1;
  uint32_t tok = fdt_u32(st + pos);
  if (tok == 1) {
    pos += 4;
    while (pos < ss && st[pos] != 0) pos++;
    pos = (pos + 4) & ~3U;
  }
  while (pos + 4 <= ss) {
    tok = fdt_u32(st + pos);
    if (tok == 1) { if (depth) (*depth)++; return (int32_t)pos; }
    if (tok == 2) { if (depth) (*depth)--; pos += 4; continue; }
    if (tok == 3) { uint32_t len = fdt_u32(st + pos + 4); pos += 12 + ((len + 3) & ~3U); continue; }
    if (tok == 4) { pos += 4; continue; }
    break;
  }
  return -1;
}
static inline int32_t FdtFirstSubnode(const void *fdt, int32_t off) {
  int32_t d = 0;
  int32_t n = FdtNextNode(fdt, off, &d);
  return (n >= 0 && d == 1) ? n : -1;
}
static inline int32_t FdtNextSubnode(const void *fdt, int32_t off) {
  int32_t d = 1;
  int32_t n = off;
  while ((n = FdtNextNode(fdt, n, &d)) >= 0) {
    if (d == 1) return n;
    if (d < 1) return -1;
  }
  return -1;
}
static inline const char *FdtGetName(const void *fdt, int32_t off) {
  const uint8_t *b = (const uint8_t *)fdt;
  return (const char *)(b + fdt_u32(b + 8) + off + 4);
}
static inline int32_t FdtPathOffset(const void *fdt, const char *path) {
  if (strcmp(path, "/") == 0) return 0;
  if (path[0] != '/') return -1;
  int32_t cur = 0;
  const char *p = path + 1;
  while (*p) {
    const char *slash = strchr(p, '/');
    size_t len = slash ? (size_t)(slash - p) : strlen(p);
    int32_t sub = FdtFirstSubnode(fdt, cur);
    int32_t found = -1;
    while (sub >= 0) {
      const char *nm = FdtGetName(fdt, sub);
      if (strlen(nm) == len && memcmp(nm, p, len) == 0) { found = sub; break; }
      sub = FdtNextSubnode(fdt, sub);
    }
    if (found < 0) return -1;
    cur = found;
    p = slash ? slash + 1 : p + len;
  }
  return cur;
}
static inline const void *FdtGetProp(const void *fdt, int32_t off, const char *name, int32_t *len_out) {
  const uint8_t *b = (const uint8_t *)fdt;
  uint32_t so = fdt_u32(b + 8), stro = fdt_u32(b + 12), ss = fdt_u32(b + 36);
  const uint8_t *st = b + so;
  uint32_t pos = (uint32_t)off;
  if (pos >= ss || fdt_u32(st + pos) != 1) return NULL;
  pos += 4;
  while (pos < ss && st[pos] != 0) pos++;
  pos = (pos + 4) & ~3U;
  while (pos + 4 <= ss) {
    uint32_t tok = fdt_u32(st + pos);
    if (tok == 4) { pos += 4; continue; }
    if (tok != 3) break;
    uint32_t len = fdt_u32(st + pos + 4);
    uint32_t nameoff = fdt_u32(st + pos + 8);
    const char *pn = (const char *)(b + stro + nameoff);
    if (strcmp(pn, name) == 0) {
      if (len_out) *len_out = (int32_t)len;
      return st + pos + 12;
    }
    pos += 12 + ((len + 3) & ~3U);
  }
  if (len_out) *len_out = -1;
  return NULL;
}
''')
    harness = work / 'harness.c'
    harness.write_text('''
#include <sys/mman.h>
#include <stdint.h>
#include <string.h>
#include "MemoryMapLib.c"

int run_prepare_at(uint64_t fdt_addr, const void *fdt_bytes, size_t fdt_len,
                   EFI_MEMORY_REGION_DESCRIPTOR *out_desc, uint8_t *out_count) {
  size_t map_len = (fdt_len + 0xfffULL) & ~0xfffULL;
  void *buf = mmap((void *)(uintptr_t)fdt_addr, map_len, PROT_READ | PROT_WRITE,
                   MAP_PRIVATE | MAP_ANON | MAP_FIXED, -1, 0);
  if (buf == MAP_FAILED) return -1;
  memcpy(buf, fdt_bytes, fdt_len);
  UkePrepareMemoryMap(buf);
  EFI_MEMORY_REGION_DESCRIPTOR *descs = NULL;
  uint8_t cnt = 0;
  GetMemoryMap(&descs, &cnt);
  *out_count = cnt;
  memcpy(out_desc, descs, cnt * sizeof(*out_desc));
  int used_prepared = (mPreparedCount != 0) ? 1 : 0;
  munmap(buf, map_len);
  return used_prepared;
}
''')
    lib = work / 'mm.dylib'
    subprocess.run([
        'clang', '-Wall', '-Wextra', '-Werror', '-fsanitize=undefined', '-fsanitize-trap=undefined', '-fno-sanitize-recover=all',
        '-shared', '-fPIC', '-I', str(work), '-I', str(MM_DIR), str(harness), '-o', str(lib)
    ], check=True)
    return ctypes.CDLL(str(lib))


def run_case(lib, fdt_addr, fdt_blob):
    out = (Descriptor * 128)()
    cnt = ctypes.c_uint8(0)
    rc = lib.run_prepare_at(ctypes.c_uint64(fdt_addr), fdt_blob, len(fdt_blob), out, ctypes.byref(cnt))
    assert rc == 1, f'UkePrepareMemoryMap fell back to static map (rc={rc})'
    return [out[i] for i in range(cnt.value)]


def main():
    with tempfile.TemporaryDirectory() as td:
        lib = compile_host(Path(td))
        memory = [(0x80000000, 0x58000000), (0xE34B0000, 0x1CB50000),
                  (0x880000000, 0x2F900000), (0x8C0000000, 0xC0000000), (0x980000000, 0x180000000)]
        reserved = [('adsp', [(0x9D400000, 0x4500000)], 'okay'),
                    ('extra', [(0xB3000000, 0x100000)], 'okay')]
        fdt_address = 0xB7F00000
        fdt = build_fdt(memory, reserved, [(0xB4000000, 0x100000)], 0xB5CD7000, 0xB7FFF4CC)
        descs = run_case(lib, fdt_address, fdt)
        assert len(descs) < 128
        ram = sorted((d for d in descs if d.Address >= 0x80000000), key=lambda d: d.Address)
        for before, after in zip(ram, ram[1:]):
            assert before.Address + before.Length <= after.Address
        for base, end in [(0xA8000000, 0xB2000000), (0xB5CD7000, 0xB8000000),
                          (0xB3000000, 0xB3100000), (0xB4000000, 0xB4100000),
                          (0xC8000000, 0xCA000000), (0xE3940000, 0xE6440000)]:
            assert not any(d.MemoryType == CONV and d.Address < end and d.Address+d.Length > base for d in descs), hex(base)
        reclaimed = sum(d.Length for d in descs if d.MemoryType == CONV and 0xA8000000 <= d.Address < 0xB8000000)
        assert reclaimed > 0
        high_sub8c = sum(d.Length for d in descs if d.MemoryType == CONV and 0x880000000 <= d.Address < 0x8C0000000)
        assert high_sub8c == 0x2F900000, f'expected 0x2F900000 bytes in 0x880..0x8C0 CONV, got {high_sub8c:#x}'
        assert not any(d.MemoryType == CONV and d.Address < 0x8C0000000 and d.Address + d.Length > 0x8AF900000 for d in descs)
        assert all(d.Length % 4096 == 0 and d.Address % 4096 == 0 for d in ram)
        print(f'PASS: Uke 12 GiB live map, {len(descs)}/128 descriptors, {reclaimed // 1024} KiB reclaimed; decode/source/FDT/firmware/display preserved')
        for size_gib, bank_end in [(8, 0xA00000000), (16, 0xC00000000)]:
            banks = [*memory[:3], (0x8C0000000, bank_end - 0x8C0000000)]
            sku_fdt = build_fdt(banks, reserved, [], 0xB5CD7000, 0xB7FFF4CC)
            sku_descs = run_case(lib, fdt_address, sku_fdt)
            high_free = [d for d in sku_descs if d.MemoryType == CONV and d.Address >= 0x8C0000000]
            assert high_free and max(d.Address + d.Length for d in high_free) == bank_end
            print(f'PASS: {size_gib} GiB high bank follows live FDT')

        # A missing high bank or damaged FDT must retain the static reservations.
        bad = build_fdt([memory[0]], reserved, [], 0xB5CD7000, 0xB7FFF4CC)
        out = (Descriptor * 128)(); count = ctypes.c_uint8()
        assert lib.run_prepare_at(ctypes.c_uint64(fdt_address), bad, len(bad), out, ctypes.byref(count)) == 0
        broken = bytearray(fdt); broken[0] = 0
        assert lib.run_prepare_at(ctypes.c_uint64(fdt_address), bytes(broken), len(broken), out, ctypes.byref(count)) == 0
        print('PASS: invalid or unrecognized bank maps preserve static reservations')

if __name__ == '__main__':
    main()
