// SPDX-License-Identifier: BSD-2-Clause-Patent
// UkeSlotGuardCore.h — Portable Android Boot Image v4 classifier and Qualcomm ABL
// GPT A/B active-slot auto-refresh logic for Xiaomi Pad 7 (SM7675 / uke).
//
// Zero OS / EDK2 dependencies so both UEFI (UkeSlotGuardDxe) and ASan/UBSan
// host unit tests execute the exact same C logic and IEEE CRC32 math.
#ifndef UKE_SLOT_GUARD_CORE_H
#define UKE_SLOT_GUARD_CORE_H

#ifndef UKE_TYPES_DEFINED
#define UKE_TYPES_DEFINED
#if defined(UKE_UEFI_TYPES)
typedef UINT8   uke_u8;
typedef UINT16  uke_u16;
typedef UINT32  uke_u32;
typedef UINT64  uke_u64;
typedef INT32   uke_i32;
typedef INT64   uke_i64;
typedef UINTN   uke_usize;
#else
#include <stdint.h>
#include <stddef.h>
typedef uint8_t  uke_u8;
typedef uint16_t uke_u16;
typedef uint32_t uke_u32;
typedef uint64_t uke_u64;
typedef int32_t  uke_i32;
typedef int64_t  uke_i64;
typedef size_t   uke_usize;
#endif
#endif

/* Qualcomm ABL GPT Partition Attributes (bits 48..55):
 *   bits 48..49: priority        (0..3)
 *   bit  50:     active          (0/1)
 *   bits 51..53: tries_remaining (0..7)
 *   bit  54:     successful      (0/1)
 *   bit  55:     unbootable      (0/1)
 */
#define UKE_GPT_ATTR_AB_MASK      0x00FF000000000000ULL
#define UKE_GPT_ATTR_ACTIVE_BIT   0x0004000000000000ULL
#define UKE_GPT_ATTR_TARGET_SLOT  0x007F000000000000ULL /* prio=3 | active=1 | tries=7 | ok=1 */

#define UKE_GPT_SECTOR_SIZE       4096u
#define UKE_GPT_ENTRY_SIZE        128u
#define UKE_GPT_MAX_ENTRIES       512u
#define UKE_UEFI_MAX_KERNEL_SIZE  (8u * 1024u * 1024u)
#define UKE_UEFI_MAX_RAMDISK_SIZE 4096u

typedef enum {
  UkeSlotNone = -1,
  UkeSlotA    = 0,
  UkeSlotB    = 1
} UKE_SLOT;

typedef enum {
  UkeBootImgUnknown = 0,
  UkeBootImgUefi    = 1,
  UkeBootImgHyperOs = 2
} UKE_BOOTIMG_KIND;

typedef struct {
  uke_u32 Valid;
  uke_u32 EntryIndex;
  uke_u64 StartLba;
  uke_u64 EndLba;
  uke_u64 Attributes;
} UKE_GPT_BOOT_INFO;

static inline uke_u16
UkeReadLe16 (const uke_u8 *P)
{
  return (uke_u16)P[0] | ((uke_u16)P[1] << 8);
}

static inline uke_u32
UkeReadLe32 (const uke_u8 *P)
{
  return (uke_u32)P[0]
       | ((uke_u32)P[1] << 8)
       | ((uke_u32)P[2] << 16)
       | ((uke_u32)P[3] << 24);
}

static inline uke_u64
UkeReadLe64 (const uke_u8 *P)
{
  return (uke_u64)UkeReadLe32 (P)
       | ((uke_u64)UkeReadLe32 (P + 4) << 32);
}

static inline void
UkeWriteLe32 (uke_u8 *P, uke_u32 V)
{
  P[0] = (uke_u8)(V & 0xFFu);
  P[1] = (uke_u8)((V >> 8) & 0xFFu);
  P[2] = (uke_u8)((V >> 16) & 0xFFu);
  P[3] = (uke_u8)((V >> 24) & 0xFFu);
}

static inline void
UkeWriteLe64 (uke_u8 *P, uke_u64 V)
{
  UkeWriteLe32 (P, (uke_u32)(V & 0xFFFFFFFFu));
  UkeWriteLe32 (P + 4, (uke_u32)(V >> 32));
}

/* Standard IEEE 802.3 / UEFI GPT CRC32 (matches gBS->CalculateCrc32). */
static inline uke_u32
UkeCrc32 (const uke_u8 *Data, uke_usize Len)
{
  uke_u32 Crc = 0xFFFFFFFFu;
  for (uke_usize i = 0u; i < Len; i++) {
    Crc ^= (uke_u32)Data[i];
    for (uke_u32 b = 0u; b < 8u; b++) {
      Crc = ((Crc & 1u) != 0u) ? ((Crc >> 1) ^ 0xEDB88320u) : (Crc >> 1);
    }
  }
  return ~Crc;
}

static inline uke_u32
UkeGptEntryIsUsed (const uke_u8 *Entry)
{
  uke_u32 NonZero = 0u;
  for (uke_u32 i = 0u; i < 16u; i++) {
    NonZero |= Entry[i];
  }
  return (NonZero != 0u) ? 1u : 0u;
}

static inline uke_u32
UkeGptEntryNameEqualsAscii (const uke_u8 *Entry, const char *Ascii)
{
  if (!UkeGptEntryIsUsed (Entry)) {
    return 0u;
  }
  uke_u32 i = 0u;
  while (i < 36u && Ascii[i] != '\0') {
    uke_u16 Ch = UkeReadLe16 (Entry + 56u + i * 2u);
    if (Ch != (uke_u16)(uke_u8)Ascii[i]) {
      return 0u;
    }
    i++;
  }
  if (Ascii[i] != '\0') {
    return 0u;
  }
  if (i < 36u && UkeReadLe16 (Entry + 56u + i * 2u) != 0u) {
    return 0u;
  }
  return 1u;
}

/* Validate a Primary GPT Header at LBA 1 and optional Partition Entry Array CRC32. */
static inline uke_u32
UkeValidateGptPrimary (
  const uke_u8 *PrimHdr,
  const uke_u8 *Entries,
  uke_u32      *OutHsz,
  uke_u32      *OutNpe,
  uke_u64      *OutAltLba,
  uke_u64      *OutPelba
  )
{
  static const uke_u8 Sig[8] = { 'E', 'F', 'I', ' ', 'P', 'A', 'R', 'T' };
  if (PrimHdr == NULL) {
    return 0u;
  }
  for (uke_u32 i = 0u; i < 8u; i++) {
    if (PrimHdr[i] != Sig[i]) {
      return 0u;
    }
  }
  uke_u32 Hsz    = UkeReadLe32 (PrimHdr + 12u);
  uke_u32 Hcrc   = UkeReadLe32 (PrimHdr + 16u);
  uke_u64 MyLba  = UkeReadLe64 (PrimHdr + 24u);
  uke_u64 AltLba = UkeReadLe64 (PrimHdr + 32u);
  uke_u64 Pelba  = UkeReadLe64 (PrimHdr + 72u);
  uke_u32 Npe    = UkeReadLe32 (PrimHdr + 80u);
  uke_u32 Pesz   = UkeReadLe32 (PrimHdr + 84u);
  uke_u32 Pecrc  = UkeReadLe32 (PrimHdr + 88u);

  if (Hsz < 92u || Hsz > 512u || Pesz != UKE_GPT_ENTRY_SIZE ||
      Npe == 0u || Npe > UKE_GPT_MAX_ENTRIES || MyLba != 1ULL || AltLba <= 1ULL) {
    return 0u;
  }

  uke_u8 TmpHdr[512];
  for (uke_u32 i = 0u; i < Hsz; i++) {
    TmpHdr[i] = PrimHdr[i];
  }
  UkeWriteLe32 (TmpHdr + 16u, 0u);
  if (UkeCrc32 (TmpHdr, Hsz) != Hcrc) {
    return 0u;
  }

  if (Entries != NULL) {
    if (UkeCrc32 (Entries, (uke_usize)Npe * UKE_GPT_ENTRY_SIZE) != Pecrc) {
      return 0u;
    }
  }

  if (OutHsz)    { *OutHsz    = Hsz; }
  if (OutNpe)    { *OutNpe    = Npe; }
  if (OutAltLba) { *OutAltLba = AltLba; }
  if (OutPelba)  { *OutPelba  = Pelba; }
  return 1u;
}

/* Validate a Backup GPT Header at ExpectedAltLba against Primary GPT metadata. */
static inline uke_u32
UkeValidateGptBackup (
  const uke_u8 *PrimHdr,
  const uke_u8 *BakHdr,
  uke_u64       ExpectedAltLba,
  uke_u64       PrimPelba,
  uke_u64       EntryBlocks,
  uke_u32       ExpectedNpe,
  uke_u64      *OutBakPelba
  )
{
  static const uke_u8 Sig[8] = { 'E', 'F', 'I', ' ', 'P', 'A', 'R', 'T' };
  if (PrimHdr == NULL || BakHdr == NULL) {
    return 0u;
  }
  for (uke_u32 i = 0u; i < 8u; i++) {
    if (BakHdr[i] != Sig[i]) {
      return 0u;
    }
  }
  uke_u32 Hsz      = UkeReadLe32 (BakHdr + 12u);
  uke_u32 Hcrc     = UkeReadLe32 (BakHdr + 16u);
  uke_u64 MyLba    = UkeReadLe64 (BakHdr + 24u);
  uke_u64 AltLba   = UkeReadLe64 (BakHdr + 32u);
  uke_u64 BakPelba = UkeReadLe64 (BakHdr + 72u);
  uke_u32 Npe      = UkeReadLe32 (BakHdr + 80u);
  uke_u32 Pesz     = UkeReadLe32 (BakHdr + 84u);
  uke_u32 BakPecrc = UkeReadLe32 (BakHdr + 88u);
  uke_u32 PriPecrc = UkeReadLe32 (PrimHdr + 88u);

  if (Hsz < 92u || Hsz > 512u || Pesz != UKE_GPT_ENTRY_SIZE ||
      Npe != ExpectedNpe || MyLba != ExpectedAltLba || AltLba != 1ULL ||
      BakPecrc != PriPecrc) {
    return 0u;
  }
  if (BakPelba < PrimPelba + EntryBlocks || BakPelba + EntryBlocks > ExpectedAltLba) {
    return 0u;
  }
  for (uke_u32 i = 56u; i < 72u; i++) {
    if (BakHdr[i] != PrimHdr[i]) {
      return 0u;
    }
  }

  uke_u8 TmpHdr[512];
  for (uke_u32 i = 0u; i < Hsz; i++) {
    TmpHdr[i] = BakHdr[i];
  }
  UkeWriteLe32 (TmpHdr + 16u, 0u);
  if (UkeCrc32 (TmpHdr, Hsz) != Hcrc) {
    return 0u;
  }

  if (OutBakPelba) {
    *OutBakPelba = BakPelba;
  }
  return 1u;
}

/* Inspect GPT entry array for boot_a and boot_b. Returns 1 iff BOTH are present. */
static inline uke_u32
UkeFindBootAbEntries (
  const uke_u8      *Entries,
  uke_u32            Npe,
  UKE_GPT_BOOT_INFO *OutBootA,
  UKE_GPT_BOOT_INFO *OutBootB
  )
{
  OutBootA->Valid = 0u;
  OutBootB->Valid = 0u;
  if (Entries == NULL || Npe > UKE_GPT_MAX_ENTRIES) {
    return 0u;
  }
  for (uke_u32 i = 0u; i < Npe; i++) {
    const uke_u8 *E = Entries + (uke_usize)i * UKE_GPT_ENTRY_SIZE;
    if (UkeGptEntryNameEqualsAscii (E, "boot_a")) {
      OutBootA->Valid      = 1u;
      OutBootA->EntryIndex = i;
      OutBootA->StartLba   = UkeReadLe64 (E + 32u);
      OutBootA->EndLba     = UkeReadLe64 (E + 40u);
      OutBootA->Attributes = UkeReadLe64 (E + 48u);
    } else if (UkeGptEntryNameEqualsAscii (E, "boot_b")) {
      OutBootB->Valid      = 1u;
      OutBootB->EntryIndex = i;
      OutBootB->StartLba   = UkeReadLe64 (E + 32u);
      OutBootB->EndLba     = UkeReadLe64 (E + 40u);
      OutBootB->Attributes = UkeReadLe64 (E + 48u);
    }
  }
  return (OutBootA->Valid && OutBootB->Valid) ? 1u : 0u;
}

/* Determine active A/B slot from boot_a and boot_b GPT attributes. */
static inline UKE_SLOT
UkeDetectActiveSlot (uke_u64 AttrA, uke_u64 AttrB)
{
  uke_u32 ActA = ((AttrA & UKE_GPT_ATTR_ACTIVE_BIT) != 0ULL) ? 1u : 0u;
  uke_u32 ActB = ((AttrB & UKE_GPT_ATTR_ACTIVE_BIT) != 0ULL) ? 1u : 0u;
  if (ActA && !ActB) {
    return UkeSlotA;
  }
  if (ActB && !ActA) {
    return UkeSlotB;
  }
  uke_u32 PrioA = (uke_u32)((AttrA >> 48) & 3ULL);
  uke_u32 PrioB = (uke_u32)((AttrB >> 48) & 3ULL);
  if (PrioB > PrioA) {
    return UkeSlotB;
  }
  if (PrioA > PrioB) {
    return UkeSlotA;
  }
  return UkeSlotNone;
}

/* Classify first 4096 bytes of a boot_a/boot_b partition (Android Boot Image v4).
 * Mu-uke.img uses 5-byte dummy ramdisk ("dummy"), so RamdiskSize <= 4096 is valid UEFI. */
static inline UKE_BOOTIMG_KIND
UkeClassifyBootHeader (const uke_u8 *Hdr)
{
  static const uke_u8 Magic[8] = { 'A', 'N', 'D', 'R', 'O', 'I', 'D', '!' };
  if (Hdr == NULL) {
    return UkeBootImgUnknown;
  }
  for (uke_u32 i = 0u; i < 8u; i++) {
    if (Hdr[i] != Magic[i]) {
      return UkeBootImgUnknown;
    }
  }
  uke_u32 KernelSize  = UkeReadLe32 (Hdr + 8u);
  uke_u32 RamdiskSize = UkeReadLe32 (Hdr + 12u);

  if (KernelSize > 0u && KernelSize < UKE_UEFI_MAX_KERNEL_SIZE &&
      RamdiskSize <= UKE_UEFI_MAX_RAMDISK_SIZE) {
    return UkeBootImgUefi;
  }
  if (KernelSize >= UKE_UEFI_MAX_KERNEL_SIZE ||
      RamdiskSize > UKE_UEFI_MAX_RAMDISK_SIZE) {
    return UkeBootImgHyperOs;
  }
  return UkeBootImgUnknown;
}

/* Return 1 iff active slot is A or B, holds UEFI, and bits 48..55 != TARGET_SLOT (0x007F). */
static inline uke_u32
UkeShouldRefreshActiveSlot (
  UKE_SLOT         ActiveSlot,
  uke_u64          ActiveBootAttr,
  UKE_BOOTIMG_KIND ActiveBootKind
  )
{
  if ((ActiveSlot != UkeSlotA && ActiveSlot != UkeSlotB) ||
      ActiveBootKind != UkeBootImgUefi) {
    return 0u;
  }
  return ((ActiveBootAttr & UKE_GPT_ATTR_AB_MASK) != UKE_GPT_ATTR_TARGET_SLOT) ? 1u : 0u;
}

/* Refresh ONLY the active boot_a or boot_b GPT entry attributes in-place,
 * preserving all bits outside UKE_GPT_ATTR_AB_MASK and updating CRCs on BOTH
 * Primary and Backup GPT headers. Returns 1 if modified, 0 otherwise. */
static inline uke_u32
UkeRefreshActiveBootEntryInPlace (
  uke_u8   *PrimHdr,
  uke_u8   *Entries,
  uke_u32   Npe,
  uke_u8   *BakHdr,
  UKE_SLOT  ActiveSlot,
  uke_u64  *OutBeforeAttr,
  uke_u64  *OutAfterAttr
  )
{
  if (PrimHdr == NULL || Entries == NULL || Npe == 0u || Npe > UKE_GPT_MAX_ENTRIES) {
    return 0u;
  }
  if (ActiveSlot != UkeSlotA && ActiveSlot != UkeSlotB) {
    return 0u;
  }

  uke_u32 PrimHsz = UkeReadLe32 (PrimHdr + 12u);
  if (PrimHsz < 92u || PrimHsz > 512u) {
    return 0u;
  }

  const char *TargetName = (ActiveSlot == UkeSlotA) ? "boot_a" : "boot_b";
  uke_u8     *TargetEntry = NULL;
  for (uke_u32 i = 0u; i < Npe; i++) {
    uke_u8 *E = Entries + (uke_usize)i * UKE_GPT_ENTRY_SIZE;
    if (UkeGptEntryNameEqualsAscii (E, TargetName)) {
      TargetEntry = E;
      break;
    }
  }
  if (TargetEntry == NULL) {
    return 0u;
  }

  uke_u64 BeforeAttr = UkeReadLe64 (TargetEntry + 48u);
  uke_u64 AfterAttr  = (BeforeAttr & ~UKE_GPT_ATTR_AB_MASK) | UKE_GPT_ATTR_TARGET_SLOT;
  if (OutBeforeAttr != NULL) { *OutBeforeAttr = BeforeAttr; }
  if (OutAfterAttr != NULL)  { *OutAfterAttr  = AfterAttr; }

  if (AfterAttr == BeforeAttr) {
    return 0u;
  }

  UkeWriteLe64 (TargetEntry + 48u, AfterAttr);

  uke_u32 NewPecrc = UkeCrc32 (Entries, (uke_usize)Npe * UKE_GPT_ENTRY_SIZE);
  UkeWriteLe32 (PrimHdr + 88u, NewPecrc);
  UkeWriteLe32 (PrimHdr + 16u, 0u);
  UkeWriteLe32 (PrimHdr + 16u, UkeCrc32 (PrimHdr, PrimHsz));

  if (BakHdr != NULL) {
    uke_u32 BakHsz = UkeReadLe32 (BakHdr + 12u);
    if (BakHsz >= 92u && BakHsz <= 512u) {
      UkeWriteLe32 (BakHdr + 88u, NewPecrc);
      UkeWriteLe32 (BakHdr + 16u, 0u);
      UkeWriteLe32 (BakHdr + 16u, UkeCrc32 (BakHdr, BakHsz));
    }
  }

  return 1u;
}

#endif /* UKE_SLOT_GUARD_CORE_H */
