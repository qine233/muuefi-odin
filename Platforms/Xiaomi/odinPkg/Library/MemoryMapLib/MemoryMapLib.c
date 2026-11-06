/*
 * odin (SM8350-AC) UEFI memory map.
 *
 * Authority: this unit's own firmware. Every row is checked against the [MemoryMap] section of
 * RawFiles/uefiplat.cfg as sliced from facts/xbl_a.img, and against the reserved-memory nodes of
 * this board's device tree cited below. The table started life as the venus map, copied entry by
 * entry so the shared LahainaPkg PEI/SMEM/IMEM assumptions kept holding - that inheritance is what
 * left six vendor-reserved regions allocatable here, and the row-by-row comparison under DDR Regions
 * records each one and what it was worth. Where the two sources disagree the reservation is taken
 * to be the wider one: Display Reserved keeps uefiplat.cfg's 0x02400000 because the device tree
 * states 0x02300000 inside it, and TZApps now ends at 0xE2800000, which is both the cfg's
 * "TZApps Reserved" end and the device tree's removed_mem 0xd8800000 + 0xa000000.
 * Only entries with an odin citation below were changed by hand; the rest match the cfg.
 * Every region name and range is a handoff contract:
 * XBL reserves the low DDR window, the Linux side reserves the PIL block, and UEFI
 * must agree with both or the OS loses memory silently.
 *
 * Vendor citations (Inkypen79/kernel_xiaomi_odin @ lineage-23.2,
 * arch/arm64/boot/dts/vendor/qcom/lahaina.dtsi):
 *   hyp_mem          0x80000000 / 0x600000   lines 298-300
 *   cmd_db           0x80860000 / 0x20000    lines 308-311
 *   xbl_uefi_log     0x80880000 / 0x14000    lines 314-316
 *   smem_mem         0x80900000 / 0x200000   lines 319-321
 *   cpucp_fw_mem     0x80b00000 / 0x100000   lines 324-326
 *   PIL block        0x85200000 upwards      lines 334-386 (camera, video, cvp, adsp,
 *                                            slpi, cdsp, ipa, gpu, spss, modem)
 *   removed_mem      0xd8800000 / 0xa000000  lines 389-391
 *   cont_splash      0xea600000 / 0x2300000  lines 484-487
 *
 * RESOLVED, and the resolution is a lifetime distinction rather than a fix: a Linux
 * "reserved-memory; no-map" node binds the operating system that boots afterwards,
 * not the firmware that ran before it. The DXE heap at 0x9b800000 is reclaimed at
 * ExitBootServices, so the modem PIL region 0x8f000000 + 0x10000000 may cover it
 * without either view being wrong. What has to be true is that the OS side never maps
 * those regions, and that list is enumerated and checked in
 * UniXNU-odin/package/OdinReservations.{h,c} (21 regions, proven non-overlapping, all
 * ending below 0xECA00000). The remaining firmware-only input is the real DRAM size,
 * which XBL reports and this port has not measured yet.
 */

#include <Library/MemoryMapLib.h>

STATIC
EFI_MEMORY_REGION_DESCRIPTOR
gMemoryDescriptor[] = {
  // Name, Address, Length, HobOption, ResourceType, ResourceAttribute, MemoryType, ArmAttribute

  // DDR Regions
  //
  // These rows are the map this unit's own firmware publishes, not a sibling board's. They were
  // compared row by row against RawFiles/uefiplat.cfg - the [MemoryMap] section sliced out of
  // facts/xbl_a.img, sha256 14ef0bd648b68f476a6cc4aed49453e5476c1375017da9e8d2940e03ef225264 - and
  // every region that cfg reserves and this table did not is now reserved here. What the comparison
  // found, all of it inherited from venusPkg's table rather than measured here:
  //
  //   Axon DMA / BOOT (0x80600000, 0x80700000)   - two 1 MiB regions the audio DSP and ABL use,
  //       allocatable here.
  //   CPU Vectors (0x9FF8C000, 1 page)           - the gap between the SEC heap and the MMU page
  //       tables. EnvDxe and XBLCore look the region up by name and this build says so on the panel:
  //       "ERROR: CPU Vectors region not present in cfg file !".
  //   Kernel (0xA0000000, 256 MiB)               - where the vendor map puts the loaded boot image.
  //       Leaving it unreserved lets the DXE allocator write over our own payload between ABL
  //       handing off and DarwinBoot reading it.
  //   Guest VM (0xD0000000, 136 MiB)             - unreserved here, so 136 MiB of hypervisor memory
  //       was ordinary free RAM.
  //   TZApps Reserved (0xDA000000, 0x08800000)   - this table stopped 30 MiB short, at 0xE0A00000,
  //       and then the row below converted 0xE1A00000..0xE2900000 into usable RAM. That range is
  //       inside secure-world memory: pages handed out from it are written by the TrustZone
  //       applications underneath whatever driver receives them.
  //   DBI Dump (0xE9600000, 15 MiB)              - the region on this SoC, listed as NoHob/MMAP_IO;
  //       the 0xE1A00000 row is venus's and is dropped.
  //   Display Reserved                           - 0x02400000 here because that is what the vendor
  //       reserves; lahaina.dtsi:484-487 describes the splash region as 0x02300000, one MiB less, so
  //       the cfg value is the superset and the frames still fit.
  //   FV Region / ABOOT FV / UEFI FD             - the firmware-volume rows were inherited from
  //       venus and are wrong for this board. The cfg reserves "FV Region" at 2 MiB (this table had
  //       4 MiB), an "ABOOT FV" of 2 MiB at 0x9FA00000 (missing here entirely), and the "UEFI FD" at
  //       3 MiB starting 0x9FC00000 (this table had 2 MiB at 0x9FD00000). The vendor SEC image links
  //       at base 0x9FC01000, which pins the FD base to 0x9FC00000, and 0x9FC00000 + 0x300000 ends
  //       exactly where SEC Heap begins.
  //
  // Rows this table keeps that the cfg does not list - HYP, CPUCP FW, the 0xC5100000 DBI mapping,
  // QTEE - reserve more than the vendor map, never less, and QTEE's range is what sits between the
  // Guest VM and TZApps rows.
  {"HYP",               0x80000000, 0x00600000, AddMem, SYS_MEM, SYS_MEM_CAP, Reserv, WRITE_BACK_XN},
  {"Axon DMA",          0x80600000, 0x00100000, AddMem, SYS_MEM, SYS_MEM_CAP, Reserv, WRITE_BACK_XN},
  {"BOOT",              0x80700000, 0x00100000, AddMem, MEM_RES, SYS_MEM_CAP, BsData, WRITE_BACK_XN},
  {"AOP CMD DB",        0x80860000, 0x00020000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"XBL Log Buffer",    0x80884000, 0x00010000, AddMem, SYS_MEM, SYS_MEM_CAP, Reserv, WRITE_BACK_XN},
  {"SMEM",              0x80900000, 0x00200000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"CPUCP FW",          0x80B00000, 0x00100000, AddMem, SYS_MEM, SYS_MEM_CAP, Reserv, UNCACHED_UNBUFFERED_XN},
  {"PIL Reserved",      0x85200000, 0x16600000, AddMem, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"DXE Heap",          0x9B800000, 0x03C00000, AddMem, SYS_MEM, SYS_MEM_CAP, Conv,   WRITE_BACK_XN},
  {"Sched Heap",        0x9F400000, 0x00400000, AddMem, SYS_MEM, SYS_MEM_CAP, BsData, WRITE_BACK_XN},
  {"FV Region",         0x9F800000, 0x00200000, AddMem, SYS_MEM, SYS_MEM_CAP, BsData, WRITE_BACK_XN},
  {"ABOOT FV",          0x9FA00000, 0x00200000, AddMem, SYS_MEM, SYS_MEM_CAP, Reserv, WRITE_BACK_XN},
  {"UEFI FD",           0x9FC00000, 0x00300000, AddMem, SYS_MEM, SYS_MEM_CAP, BsData, WRITE_BACK},
  {"SEC Heap",          0x9FF00000, 0x0008C000, AddMem, SYS_MEM, SYS_MEM_CAP, BsData, WRITE_BACK_XN},
  {"CPU Vectors",       0x9FF8C000, 0x00001000, AddMem, SYS_MEM, SYS_MEM_CAP, BsData, WRITE_BACK},
  {"MMU PageTables",    0x9FF8D000, 0x00003000, AddMem, SYS_MEM, SYS_MEM_CAP, BsData, WRITE_BACK_XN},
  {"UEFI Stack",        0x9FF90000, 0x00040000, AddMem, SYS_MEM, SYS_MEM_CAP, BsData, WRITE_BACK_XN},
  {"Log Buffer",        0x9FFF7000, 0x00008000, AddMem, SYS_MEM, SYS_MEM_CAP, RtData, WRITE_BACK_XN},
  {"Info Blk",          0x9FFFF000, 0x00001000, AddMem, SYS_MEM, SYS_MEM_CAP, RtData, WRITE_BACK_XN},
  {"Kernel",            0xA0000000, 0x10000000, AddMem, SYS_MEM, SYS_MEM_CAP, Reserv, WRITE_BACK_XN},
  {"DBI Dump",          0xC5100000, 0x01100000, NoHob,  MMAP_IO, INITIALIZED, Conv,   UNCACHED_UNBUFFERED_XN},
  {"Guest VM",          0xD0000000, 0x08800000, AddMem, SYS_MEM, SYS_MEM_CAP, Reserv, WRITE_BACK_XN},
  {"QTEE",              0xD8800000, 0x01800000, HobOnlyNoCacheSetting, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"TZApps",            0xDA000000, 0x08800000, HobOnlyNoCacheSetting, MEM_RES, UNCACHEABLE, Reserv, UNCACHED_UNBUFFERED_XN},
  {"DBI Dump",          0xE9600000, 0x00F00000, NoHob,  MMAP_IO, INITIALIZED, Conv,   UNCACHED_UNBUFFERED_XN},

  {"Display Reserved",  0xEA600000, 0x02400000, AddMem, MEM_RES, SYS_MEM_CAP, Reserv, WRITE_THROUGH_XN},

  // Other Memory Regions
  {"IMEM Base",         0x14680000, 0x00040000, NoHob,  MMAP_IO, INITIALIZED, Conv,   NS_DEVICE},
  {"IMEM Cookie Base",  0x146BF000, 0x00001000, AddDev, MMAP_IO, INITIALIZED, Conv,   NS_DEVICE},

  // Register Regions
  {"IPC_ROUTER_TOP",    0x00400000, 0x00100000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"SECURITY CONTROL",  0x00780000, 0x00007000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"QUP",               0x00800000, 0x00300000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"PRNG_CFG_PRNG",     0x010D0000, 0x00010000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"PCIE_4_AHB",        0x01C00000, 0x00008000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"PCIE_3B_AHB",       0x01C08000, 0x00008000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"PCIE_3A_AHB",       0x01C10000, 0x00008000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"PCIE_2B_AHB",       0x01C18000, 0x00008000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"PCIE_2A_AHB",       0x01C20000, 0x00008000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"PCIE_1_AHB",        0x01C28000, 0x00008000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"PCIE_0_AHB",        0x01C30000, 0x00008000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"CRYPTO0 CRYPTO",    0x01DC0000, 0x00040000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"TCSR_TCSR_REGS",    0x01F00000, 0x00100000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"PERIPH_SS",         0x08800000, 0x00200000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"USB",               0x0A600000, 0x04000000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"AOSS",              0x0B000000, 0x04000000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"TLMM_WEST",         0x0F100000, 0x00300000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"TLMM_SOUTH",        0x0F500000, 0x00300000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"TLMM_NORTH",        0x0F900000, 0x00300000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"SMMU",              0x15000000, 0x000D0000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"USB4",              0x15600000, 0x00200000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"APSS_HM",           0x17800000, 0x00D99000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"PCIE_4_AXI",        0x30000000, 0x02000000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"PCIE_3B_AXI",       0x32000000, 0x02000000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"PCIE_3A_AXI",       0x34000000, 0x02000000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"PCIE_2B_AXI",       0x38000000, 0x02000000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"PCIE_2A_AXI",       0x3C000000, 0x02000000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"PCIE_1_AXI",        0x40000000, 0x02000000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE},
  {"PCIE_0_AXI",        0x60000000, 0x02000000, AddDev, MMAP_IO, UNCACHEABLE, MmIO,   NS_DEVICE}
};

VOID
GetMemoryMap (
  OUT EFI_MEMORY_REGION_DESCRIPTOR **MemoryDescriptor,
  OUT UINT8                         *MemoryDescriptorCount)
{
  *MemoryDescriptor      = gMemoryDescriptor;
  *MemoryDescriptorCount = ARRAY_SIZE (gMemoryDescriptor);
}
