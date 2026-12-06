// SPDX-License-Identifier: BSD-3-Clause
// uke (Xiaomi Pad 7, SM7675) UEFI memory map.
// Reserved-memory ranges come from the live stock DT (uke-live.dtb).
// UEFI-owned ranges follow the Mu-Silicium FD/stack layout used by muyu/sheng.
#include <Library/MemoryMapLib.h>
#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/FdtLib.h>
#include "UkeMemoryMap.h"

STATIC EFI_MEMORY_REGION_DESCRIPTOR gMemoryDescriptor[] = {
  {"gunyah_hyp_region@80000000", 0x80000000, 0x00E00000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"cpusys_vm_region@80e00000", 0x80E00000, 0x00400000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"tags_region@81200000", 0x81200000, 0x004E0000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"dump_display_region@816e0000", 0x816E0000, 0x00001000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"xbl_dtlog_region@81a00000", 0x81A00000, 0x00040000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"aop_image_region@81c00000", 0x81C00000, 0x00060000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"aop_cmd_db_region@81c60000", 0x81C60000, 0x00020000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"aop_config_region@81c80000", 0x81C80000, 0x00020000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"tme_crash_dump_region@81ca0000", 0x81CA0000, 0x00040000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"tme_log_region@81ce0000", 0x81CE0000, 0x00004000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"uefi_log_region@81ce4000", 0x81CE4000, 0x00010000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"chipinfo_region@81cf4000", 0x81CF4000, 0x00001000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"secdata_apss_region@81cff000", 0x81CFF000, 0x00001000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"smem_region@81d00000", 0x81D00000, 0x00200000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"adsp_mhi_region@81f00000", 0x81F00000, 0x00020000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"pvm_fw_region@824a0000", 0x824A0000, 0x00100000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"hyp_mem_database@825a0000", 0x825A0000, 0x00060000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"global_sync_region@82600000", 0x82600000, 0x00100000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"tz_stat_region@82700000", 0x82700000, 0x00100000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"qdss_apps_region@82800000", 0x82800000, 0x02000000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"xbl_ramdump_region@84a00000", 0x84A00000, 0x00200000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"dsm_partition_1_region@86b00000", 0x86B00000, 0x03700000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  // Stock uke DT marks mpss_region status="disabled" (Wi-Fi-only tablet, no cellular modem).
  // Reclaim the 2 MiB-aligned 204 MiB body as Conv and keep a 1 MiB guard before q6_mpss_dtb_region@98900000.
  {"mpss_reclaim@8bc00000", 0x8BC00000, 0x0CC00000, AddMem, SYS_MEM, SYS_MEM_CAP, Conv, WRITE_BACK_XN},
  {"mpss_guard@98800000", 0x98800000, 0x00100000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"q6_mpss_dtb_region@98900000", 0x98900000, 0x00080000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"ipa_fw_region@98980000", 0x98980000, 0x00010000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"ipa_gsi_region@98990000", 0x98990000, 0x0000A000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"gpu_microcode_region@9899a000", 0x9899A000, 0x00002000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"video_region@9899c000", 0x9899C000, 0x00800000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"cvp_region@9919c000", 0x9919C000, 0x00700000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"cdsp_region@99900000", 0x99900000, 0x01400000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"q6_cdsp_dtb_region@9ad00000", 0x9AD00000, 0x00080000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"camera_region@9b300000", 0x9B300000, 0x00800000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"wpss_region@9bb00000", 0x9BB00000, 0x01900000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"adspslpi_region@9d400000", 0x9D400000, 0x04500000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"q6_adsp_dtb_region@a1900000", 0xA1900000, 0x00080000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"wlan_msa_region@a6400000", 0xA6400000, 0x00C00000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"xbl_sc_region@d8000000", 0xD8000000, 0x00040000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"cpucp_fw_region@d8040000", 0xD8040000, 0x001C0000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"reserved_region@d8200000", 0xD8200000, 0x000E0000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"qtee_region@d82e0000", 0xD82E0000, 0x00520000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"tatags_region@d8800000", 0xD8800000, 0x093B0000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"reserved_region@e1bb0000", 0xE1BB0000, 0x00190000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"Display Reserved", 0xE3940000, 0x02B00000, AddMem, MEM_RES, SYS_MEM_CAP, Reserv, WRITE_THROUGH_XN},
  // Stock uke DT marks trust_ui_vm_region (68 MiB) and oem_vm_region (76 MiB) as reusable CMA.
  {"trust_ui_vm_region@f3800000", 0xF3800000, 0x04400000, AddMem, SYS_MEM, SYS_MEM_CAP, Conv, WRITE_BACK_XN},
  {"oem_vm_region@f7c00000", 0xF7C00000, 0x04C00000, AddMem, SYS_MEM, SYS_MEM_CAP, Conv, WRITE_BACK_XN},
  {"llcc_lpi_region@ff800000", 0xFF800000, 0x00380000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  // GMU pool (the ADT's gmu-memory node): the physical pages of the GMU payloads, adopted by the
  // NativeAdreno driver over IODeviceMemory::withRange instead of allocated from the kernel VM.
  // Reserved here so neither UEFI's allocator nor the kernel ever hands these pages out. The
  // address sits in the otherwise unlisted 2-4 GiB hole (0xC3A00000..0xD8000000), where the
  // panic-pram experiment (0xC4000000) already proved writable DRAM.
  {"GMU Pool", 0xC8000000, 0x02000000, AddMem, SYS_MEM, SYS_MEM_CAP, Reserv, WRITE_BACK_XN},
  {"FD Reserved", 0xA7000000, 0x00100000, AddMem, SYS_MEM, SYS_MEM_CAP, BsData, WRITE_BACK},
  {"UEFI FD", 0xA7100000, 0x00300000, AddMem, SYS_MEM, SYS_MEM_CAP, BsData, WRITE_BACK},
  {"UEFI FD Reserved", 0xA7400000, 0x00200000, AddMem, SYS_MEM, SYS_MEM_CAP, BsData, WRITE_BACK},
  {"Info Blk", 0xA7601000, 0x00001000, AddMem, SYS_MEM, SYS_MEM_CAP, RtData, WRITE_BACK_XN},
  {"MMU PageTables", 0xA7602000, 0x00003000, AddMem, SYS_MEM, SYS_MEM_CAP, BsData, WRITE_BACK_XN},
  {"Log Buffer", 0xA7605000, 0x00008000, AddMem, SYS_MEM, SYS_MEM_CAP, RtData, WRITE_BACK_XN},
  {"UEFI Stack", 0xA760D000, 0x00040000, AddMem, SYS_MEM, SYS_MEM_CAP, BsData, WRITE_BACK_XN},
  {"SEC Heap", 0xA764D000, 0x0008C000, AddMem, SYS_MEM, SYS_MEM_CAP, BsData, WRITE_BACK_XN},
  {"Sched Heap", 0xA76D9000, 0x00400000, AddMem, SYS_MEM, SYS_MEM_CAP, BsData, WRITE_BACK_XN},
  {"FV Region", 0xA7AD9000, 0x00400000, AddMem, SYS_MEM, SYS_MEM_CAP, BsData, WRITE_BACK_XN},
  {"UEFI RESV", 0xA7ED9000, 0x00127000, AddMem, SYS_MEM, SYS_MEM_CAP, BsData, WRITE_BACK_XN},
  // ABL relocates the vendor ramdisk; the image header's 0x01000000 is not its live address.
  // Device evidence: /chosen initrd 0xB2D51000..0xB7FFF41C (docs/PROGRESS.md), and stock
  // uke-live.dts has 0xB5CD7000..0xB7FFF4CC. Keep sheng's 0xA8000000..0xB8000000 boot
  // handoff reservation before SEC constructs the HOB heap or DXE starts allocating.
  // The runtime FDT remains authoritative; PublishInitrd rejects an unreserved range.
  {"ABL Boot Handoff", 0xA8000000, 0x10000000, AddMem, MEM_RES, SYS_MEM_CAP, Reserv, WRITE_BACK_XN},
  // Keep sheng's DXE start too: its intervening 43 MiB is a display carveout.
  // uke's display is elsewhere, so retain this interval as a conservative
  // handoff guard for the live FDT/bootconfig until their addresses are measured.
  {"ABL Handoff Guard", 0xB8000000, 0x02B00000, AddMem, MEM_RES, SYS_MEM_CAP, Reserv, WRITE_BACK_XN},
  {"DXE Heap", 0xBAB00000, 0x08F00000, AddMem, SYS_MEM, SYS_MEM_CAP, Conv, WRITE_BACK_XN},
  // High DRAM banks from the live DT /memory reg (uke-live.dtb, 12 GB device): the SM7675 puts most
  // RAM above 4 GiB exactly like SM8550, and the two ranges are physically adjacent, so DarwinBoot's
  // RunEnd merges them into one 9 GiB conventional run (0x8C0000000..0xB00000000). Declared statically
  // the sheng way (uefi-sheng MemoryMapLib "DRAM bank 1 low/high"), because gDS->AddMemorySpace in
  // UkeBootMemoryDxe cannot map ranges outside the SEC page tables (its ADD_BELOW = SIZE_4GB).
  // 0x880000000/0x8B0000000/0x8B8100000 pieces are left out until the big run is validated.
  {"DRAM bank high 0x8C0000000", 0x8C0000000, 0xC0000000, AddMem, SYS_MEM, SYS_MEM_CAP, Conv, WRITE_BACK_XN},
  {"DRAM bank high 0x980000000", 0x980000000, 0x180000000, AddMem, SYS_MEM, SYS_MEM_CAP, Conv, WRITE_BACK_XN},
  {"IMEM Base", 0x14680000, 0x0002A000, NoHob, MMAP_IO, INITIALIZED, Conv, NS_DEVICE},
  {"IMEM Cookie Base", 0x146AA000, 0x00016000, AddDev, MMAP_IO, INITIALIZED, Conv, NS_DEVICE},
  {"IPC_ROUTER_TOP", 0x00400000, 0x00100000, AddDev, MMAP_IO, UNCACHEABLE, MmIO, NS_DEVICE},
  {"SECURITY CONTROL", 0x00780000, 0x00007000, AddDev, MMAP_IO, UNCACHEABLE, MmIO, NS_DEVICE},
  {"QUP", 0x00800000, 0x00300000, AddDev, MMAP_IO, UNCACHEABLE, MmIO, NS_DEVICE},
  {"PRNG_CFG_PRNG", 0x010C0000, 0x0000C000, AddDev, MMAP_IO, UNCACHEABLE, MmIO, NS_DEVICE},
  {"CRYPTO0 CRYPTO", 0x01DC0000, 0x00040000, AddDev, MMAP_IO, UNCACHEABLE, MmIO, NS_DEVICE},
  {"CORE_TOP_CSR", 0x01F00000, 0x00100000, AddDev, MMAP_IO, UNCACHEABLE, MmIO, NS_DEVICE},
  {"PERIPH_SS", 0x08800000, 0x00100000, AddDev, MMAP_IO, UNCACHEABLE, MmIO, NS_DEVICE},
  {"USB", 0x0A600000, 0x00200000, AddDev, MMAP_IO, UNCACHEABLE, MmIO, NS_DEVICE},
  {"AOSS", 0x0B000000, 0x04000000, AddDev, MMAP_IO, UNCACHEABLE, MmIO, NS_DEVICE},
  {"TLMM", 0x0F000000, 0x01000000, AddDev, MMAP_IO, UNCACHEABLE, MmIO, NS_DEVICE},
  {"SMMU", 0x15000000, 0x00200000, AddDev, MMAP_IO, UNCACHEABLE, MmIO, NS_DEVICE},
  {"APSS_HM", 0x17000000, 0x02000000, AddDev, MMAP_IO, UNCACHEABLE, MmIO, NS_DEVICE},
};

// Dynamic range handling adapted from UniXNU/uefi-sheng@4e782bdc (MIT).
#define UKE_RANGE_LIMIT MAX_ARM_MEMORY_REGION_DESCRIPTOR_COUNT
#define UKE_PAGE_MASK 0xfffULL

typedef struct { UINT64 Base; UINT64 End; } UKE_RAM_RANGE;
STATIC EFI_MEMORY_REGION_DESCRIPTOR mPrepared[UKE_RANGE_LIMIT];
STATIC UINTN mPreparedCount;

STATIC BOOLEAN
UkeEnabled (CONST VOID *Fdt, INT32 Node)
{
  INT32 Length;
  CONST CHAR8 *Status = FdtGetProp (Fdt, Node, "status", &Length);
  return Status == NULL ||
    (Length == 3 && CompareMem (Status, "ok", 3) == 0) ||
    (Length == 5 && CompareMem (Status, "okay", 5) == 0);
}

STATIC BOOLEAN
UkeRanges (CONST VOID *Fdt, INT32 Node, UKE_RAM_RANGE *Ranges, UINTN *Count)
{
  INT32 Length;
  CONST UINT8 *Reg = FdtGetProp (Fdt, Node, "reg", &Length);
  if (Reg == NULL) { return TRUE; }
  if (Length < 0 || (Length % 16) != 0) { return FALSE; }
  for (INT32 At = 0; At < Length; At += 16) {
    UINT64 Base = Fdt64ToCpu (ReadUnaligned64 (Reg + At));
    UINT64 Size = Fdt64ToCpu (ReadUnaligned64 (Reg + At + 8));
    if (Size == 0) { continue; }
    if (Size > MAX_UINT64 - Base || *Count == UKE_RANGE_LIMIT) { return FALSE; }
    Ranges[(*Count)++] = (UKE_RAM_RANGE){Base, Base + Size};
  }
  return TRUE;
}

STATIC BOOLEAN
UkeTwoCells (CONST VOID *Fdt, INT32 Node, CONST CHAR8 *Name)
{
  INT32 Length;
  CONST VOID *Value = FdtGetProp (Fdt, Node, Name, &Length);
  return Value != NULL && Length == 4 && Fdt32ToCpu (ReadUnaligned32 (Value)) == 2;
}

STATIC BOOLEAN
UkeCut (UKE_RAM_RANGE *Ranges, UINTN *Count, UKE_RAM_RANGE Cut)
{
  UKE_RAM_RANGE Out[UKE_RANGE_LIMIT];
  UINTN Used = 0;
  for (UINTN I = 0; I < *Count; I++) {
    UKE_RAM_RANGE R = Ranges[I];
    if (R.End <= Cut.Base || R.Base >= Cut.End) {
      if (Used == UKE_RANGE_LIMIT) { return FALSE; }
      Out[Used++] = R;
    } else {
      if (R.Base < Cut.Base) {
        if (Used == UKE_RANGE_LIMIT) { return FALSE; }
        Out[Used++] = (UKE_RAM_RANGE){R.Base, Cut.Base};
      }
      if (R.End > Cut.End) {
        if (Used == UKE_RANGE_LIMIT) { return FALSE; }
        Out[Used++] = (UKE_RAM_RANGE){Cut.End, R.End};
      }
    }
  }
  CopyMem (Ranges, Out, Used * sizeof (*Out));
  *Count = Used;
  return TRUE;
}

STATIC BOOLEAN
UkeAppend (EFI_MEMORY_REGION_DESCRIPTOR Descriptor, UINT64 Base, UINT64 End, UINTN *Count)
{
  if (End <= Base) { return TRUE; }
  if ((Base | End) & UKE_PAGE_MASK) { return FALSE; }
  if (*Count >= UKE_RANGE_LIMIT - 1) { return FALSE; }
  Descriptor.Address = Base;
  Descriptor.Length = End - Base;
  mPrepared[(*Count)++] = Descriptor;
  return TRUE;
}

STATIC EFI_MEMORY_REGION_DESCRIPTOR
UkeFreeDescriptor (VOID)
{
  EFI_MEMORY_REGION_DESCRIPTOR Result = {
    "FDT RAM", 0, 0, AddMem, SYS_MEM, SYS_MEM_CAP, Conv, WRITE_BACK_XN
  };
  return Result;
}

STATIC BOOLEAN
UkeInitrd (CONST VOID *Fdt, UKE_RAM_RANGE *Range)
{
  INT32 Chosen = FdtPathOffset (Fdt, "/chosen");
  INT32 StartLength, EndLength;
  if (Chosen < 0) { return FALSE; }
  CONST VOID *Start = FdtGetProp (Fdt, Chosen, "linux,initrd-start", &StartLength);
  CONST VOID *End = FdtGetProp (Fdt, Chosen, "linux,initrd-end", &EndLength);
  if (Start == NULL || End == NULL || (StartLength != 4 && StartLength != 8) ||
      (EndLength != 4 && EndLength != 8)) { return FALSE; }
  Range->Base = StartLength == 4 ? Fdt32ToCpu (ReadUnaligned32 (Start)) :
    Fdt64ToCpu (ReadUnaligned64 (Start));
  Range->End = EndLength == 4 ? Fdt32ToCpu (ReadUnaligned32 (End)) :
    Fdt64ToCpu (ReadUnaligned64 (End));
  return Range->Base < Range->End && Range->End <= MAX_UINT64 - UKE_PAGE_MASK;
}


VOID
UkePrepareMemoryMap (IN CONST VOID *Fdt)
{
  UKE_RAM_RANGE Free[UKE_RANGE_LIMIT];
  UKE_RAM_RANGE Reserved[UKE_RANGE_LIMIT];
  UKE_RAM_RANGE Inputs[3];
  UINTN FreeCount = 0, ReservedCount = 0, Count = 0;
  INT32 Root, Memory, Res, Length;
  CONST VOID *Value;

  mPreparedCount = 0;
  if (Fdt == NULL || ((UINTN)Fdt & 3) || FdtCheckHeader (Fdt) != 0) { return; }
  Root = FdtPathOffset (Fdt, "/");
  Memory = FdtPathOffset (Fdt, "/memory");
  Res = FdtPathOffset (Fdt, "/reserved-memory");
  // Support both 8 GiB (0x8c0000000..0xa00000000) and 12 GiB (0x8c0000000..0xb00000000) Uke SKUs.
  if (Root < 0 || Memory < 0 || Res < 0 ||
      !UkeTwoCells (Fdt, Root, "#address-cells") || !UkeTwoCells (Fdt, Root, "#size-cells") ||
      !UkeTwoCells (Fdt, Res, "#address-cells") || !UkeTwoCells (Fdt, Res, "#size-cells")) { return; }
  Value = FdtGetProp (Fdt, Memory, "ddr_size", &Length);
  if (Value == NULL || Length != 4) { return; }
  UINT32 DdrSize = Fdt32ToCpu (ReadUnaligned32 (Value));
  if ((DdrSize != 8 && DdrSize != 12) ||
      !UkeEnabled (Fdt, Memory) || !UkeRanges (Fdt, Memory, Free, &FreeCount) ||
      FreeCount == 0 || !UkeInitrd (Fdt, &Inputs[0])) { return; }
  UINT64 HighMax = (DdrSize == 8) ? 0xa00000000ULL : 0xb00000000ULL;
  UINTN HighBanks = 0;
  for (UINTN I = 0; I < FreeCount; I++) {
    UINT64 Base = Free[I].Base;
    UINT64 End = Free[I].End;
    if (!((Base >= 0x80000000ULL && End <= 0x100000000ULL) ||
          (Base >= 0x880000000ULL && End <= HighMax))) { return; }
    if (DdrSize == 8) {
      if (Base == 0x8c0000000ULL && End == 0xa00000000ULL) { HighBanks = 3; }
    } else {
      if (Base == 0x8c0000000ULL && End == 0x980000000ULL) { HighBanks |= 1; }
      if (Base == 0x980000000ULL && End == 0xb00000000ULL) { HighBanks |= 2; }
    }
    for (UINTN J = 0; J < I; J++) {
      if (Base < Free[J].End && End > Free[J].Base) { return; }
    }
  }
  if (HighBanks != 3) { return; }
  for (INT32 Node = FdtFirstSubnode (Fdt, Res); Node >= 0; Node = FdtNextSubnode (Fdt, Node)) {
    CONST CHAR8 *Name = FdtGetName (Fdt, Node, NULL);
    if (Name != NULL &&
        (AsciiStrCmp (Name, "trust_ui_vm_region@f3800000") == 0 ||
         AsciiStrCmp (Name, "oem_vm_region@f7c00000") == 0)) {
      continue;
    }
    if (UkeEnabled (Fdt, Node) && !UkeRanges (Fdt, Node, Reserved, &ReservedCount)) { return; }
  }
  // Preserve the FDT reservation block, including entries outside /reserved-memory.
  UINT32 Total = FdtTotalSize (Fdt);
  UINT32 Offset = Fdt32ToCpu (ReadUnaligned32 ((CONST UINT8 *)Fdt + 16));
  BOOLEAN Terminated = FALSE;
  if (Total < 40 || Total > SIZE_4MB || Offset < 40 || (Offset & 7)) { return; }
  while (Offset <= Total && Total - Offset >= 16) {
    UINT64 Base = Fdt64ToCpu (ReadUnaligned64 ((CONST UINT8 *)Fdt + Offset));
    UINT64 Size = Fdt64ToCpu (ReadUnaligned64 ((CONST UINT8 *)Fdt + Offset + 8));
    Offset += 16;
    if (Base == 0 && Size == 0) { Terminated = TRUE; break; }
    if (Size > MAX_UINT64 - Base || ReservedCount == UKE_RANGE_LIMIT) { return; }
    Reserved[ReservedCount++] = (UKE_RAM_RANGE){Base, Base + Size};
  }
  if (!Terminated) { return; }
  for (UINTN I = 0; I < ReservedCount; I++) {
    if (!UkeCut (Free, &FreeCount, Reserved[I])) { return; }
  }
  // Keep the ADSP's fixed DMA buffer and both ABL handoff inputs out of DXE allocations.
  if (!UkeCut (Free, &FreeCount, (UKE_RAM_RANGE){0xd0000000, 0xd0010000}) ||
      (UINT64)(UINTN)Fdt > MAX_UINT64 - Total - UKE_PAGE_MASK) { return; }
  Inputs[1] = (UKE_RAM_RANGE){(UINT64)(UINTN)Fdt, (UINT64)(UINTN)Fdt + Total};
  // UkeBootMemoryDxe decodes the 160 MiB FAT here before it publishes BlockIo.
  // Keep this destination reserved through SEC/DXE; DarwinBoot later releases
  // its verified payload pages from the final ExitBootServices map.
  Inputs[2] = (UKE_RAM_RANGE){0xa8000000ULL, 0xb2000000ULL};
  // Keep verified sub-8C high-bank fragments (0x880000000, 0x8b0000000, 0x8ba100000; +952 MiB).
  for (UINTN I = 0; I < ARRAY_SIZE (Inputs); I++) {
    if (!((Inputs[I].Base >= 0x80000000ULL && Inputs[I].End <= 0x100000000ULL) ||
          (Inputs[I].Base >= 0x880000000ULL && Inputs[I].End <= HighMax))) { return; }
    Inputs[I].Base &= ~UKE_PAGE_MASK;
    Inputs[I].End = (Inputs[I].End + UKE_PAGE_MASK) & ~UKE_PAGE_MASK;
    if (!UkeCut (Free, &FreeCount, Inputs[I])) { return; }
  }
  for (UINTN I = 0; I < ARRAY_SIZE (gMemoryDescriptor); I++) {
    EFI_MEMORY_REGION_DESCRIPTOR D = gMemoryDescriptor[I];
    // Upstream uefi-sheng#9 reclamation, with Uke's compressed source, decode
    // destination and live FDT removed before the legacy handoff is split.
    BOOLEAN Reclaim = D.Address == 0xa8000000ULL &&
      AsciiStrCmp (D.Name, "ABL Boot Handoff") == 0;
    // Existing free memory is also bounded by the live bank table. In particular,
    // the stale 0xe671d000 run must not include the inaccessible firmware gap.
    BOOLEAN ExistingFree = D.MemoryType == Conv && D.ResourceType == SYS_MEM;
    if (!Reclaim && !ExistingFree) {
      if (!UkeAppend (D, D.Address, D.Address + D.Length, &Count)) { return; }
      continue;
    }
    UKE_RAM_RANGE Keep[UKE_RANGE_LIMIT] = {{D.Address, D.Address + D.Length}};
    UINTN KeepCount = 1;
    for (UINTN J = 0; J < FreeCount; J++) {
      UINT64 Base = MAX (D.Address, Free[J].Base);
      UINT64 End = MIN (D.Address + D.Length, Free[J].End);
      Base = (Base + 0xfff) & ~0xfffULL;
      End &= ~0xfffULL;
      if (Base >= End) { continue; }
      EFI_MEMORY_REGION_DESCRIPTOR Available = ExistingFree ? D : UkeFreeDescriptor ();
      if (!UkeAppend (Available, Base, End, &Count) ||
          !UkeCut (Keep, &KeepCount, (UKE_RAM_RANGE){Base, End})) { return; }
    }
    // Unproven parts stay reserved, including active firmware and peripheral ranges.
    for (UINTN J = 0; J < KeepCount; J++) {
      if (ExistingFree && Keep[J].Base >= HighMax) { continue; }
      EFI_MEMORY_REGION_DESCRIPTOR Held = D;
      if (ExistingFree) {
        Held.ResourceType = MEM_RES;
        Held.MemoryType = Reserv;
        Held.HobOption = HobOnlyNoCacheSetting;
        // Boot inputs are explicitly mapped below.
        for (UINTN K = 0; K < ARRAY_SIZE (Inputs); K++) {
          if (Inputs[K].Base < Keep[J].End && Inputs[K].End > Keep[J].Base) {
            Held.HobOption = AddMem;
            break;
          }
        }
      }
      if (!UkeAppend (Held, Keep[J].Base, Keep[J].End, &Count)) { return; }
    }
  }
  // Map handoff inputs that lie in gaps in the original firmware map.
  for (UINTN I = 0; I < ARRAY_SIZE (Inputs); I++) {
    UKE_RAM_RANGE Missing[UKE_RANGE_LIMIT] = {Inputs[I]};
    UINTN MissingCount = 1;
    for (UINTN J = 0; J < Count; J++) {
      if (!UkeCut (Missing, &MissingCount, (UKE_RAM_RANGE){mPrepared[J].Address,
          mPrepared[J].Address + mPrepared[J].Length})) { return; }
    }
    EFI_MEMORY_REGION_DESCRIPTOR Held = {
      "ABL input", 0, 0, AddMem, MEM_RES, SYS_MEM_CAP, Reserv, WRITE_BACK_XN
    };
    for (UINTN J = 0; J < MissingCount; J++) {
      if (!UkeAppend (Held, Missing[J].Base, Missing[J].End, &Count)) { return; }
    }
  }
  // Add bank fragments omitted by the static map, including the 30 MiB high run.
  for (UINTN I = 0; I < Count; I++) {
    if (!UkeCut (Free, &FreeCount, (UKE_RAM_RANGE){mPrepared[I].Address,
        mPrepared[I].Address + mPrepared[I].Length})) { return; }
  }
  for (UINTN I = 0; I < FreeCount; I++) {
    UINT64 Base = (Free[I].Base + 0xfff) & ~0xfffULL;
    UINT64 End = Free[I].End & ~0xfffULL;
    if (!UkeAppend (UkeFreeDescriptor (), Base, End, &Count)) { return; }
  }
  mPreparedCount = Count;
}

VOID
GetMemoryMap (
  OUT EFI_MEMORY_REGION_DESCRIPTOR **MemoryDescriptor,
  OUT UINT8                         *MemoryDescriptorCount)
{
  // Pass Data
  *MemoryDescriptor      = mPreparedCount ? mPrepared : gMemoryDescriptor;
  *MemoryDescriptorCount = mPreparedCount ? (UINT8)mPreparedCount : ARRAY_SIZE (gMemoryDescriptor);
}
