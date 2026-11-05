# odin ACPI tables

`odin.fdf` and `odin.dsc` reference `odin/AcpiTables.inf`. That path resolves inside the
**Silicium-ACPI submodule** (`https://github.com/Project-Silicium/Silicium-ACPI`), which
`uefi-sheng` pins at commit `2d465ad77c25de908f0ec7bdfcb57f865b61233c` and which holds every device's
table manifest and blobs. This directory is an overlay: keep it next to the firmware package, and
install it into the submodule checkout when building.

```sh
git clone https://github.com/Project-Silicium/Silicium-ACPI.git
git -C Silicium-ACPI checkout 2d465ad77c25de908f0ec7bdfcb57f865b61233c
cp -R uefi-odin/ACPI/Platforms/Xiaomi/odin Silicium-ACPI/Platforms/Xiaomi/
```

It is not committed into that repository because the submodule pointer is upstream's to move, and
because the one file that actually differs per device - `DSDT.aml` - does not exist for odin yet.

## What is already available for this SoC

The SM8350 table set is published, so odin needs no new SoC-level work:

| Table | Source in the pinned submodule | |
| --- | --- | --- |
| APIC, FACP, GTDT, IORT, MCFG, PPTT, DBG2 | `Silicon/Qualcomm/Lahaina/*.aml` | plus `Decompiled/*.dsl` readable sources |
| minimal DSDT template | `Silicon/Qualcomm/Lahaina/DSDT_Minimal.asl` | eight `ACPI0007` CPU devices only |
| shared SSDT | `Common/SSDT.aml` | |
| a sibling SM8350 board | `Platforms/Xiaomi/venus/{AcpiTables.inf,DSDT.aml,Decompiled/DSDT.dsl}` | the reference this overlay copies its shape from |

`venus` (Mi 11) is SM8350 too, which is why `venusPkg` was a legitimate base for `odinPkg` and why
its `AcpiTables.inf` needed no SoC change - only `DSDT.aml`.

## Producing `odin/DSDT.aml`

The DSDT is not authored by this port: on these boards it is produced by the vendor firmware and
describes the board's own peripherals. Copying another unit's table would describe devices odin does
not have, and hide ones it does. Two routes, in order of preference:

```sh
# 1. from Android, no flashing involved
adb root
adb shell 'ls /sys/firmware/acpi/tables'         # if the vendor kernel exposes them
adb pull /sys/firmware/acpi/tables/DSDT odin/DSDT.aml

# 2. from the firmware image itself: the FV containing the tables, then extract
#    (same boundary as Binaries/odin - see Platforms/Xiaomi/odinPkg/Firmware-Binaries.md)
mount -o ro odin_system.img /mnt            # the partition holding the EFI firmware volumes
find /mnt -name '*.img' | xargs -I{} fdump -i {} -o fv.bin
 UEFITool_NE2_AE64 -x fv.bin                # locate the DSDT file (GUID 416D6574-...A5C4)
```

## What this unit rules out (measured 2026-11-06)

Route 1 is not available on odin, and route 2 as written is not either:

| Check | Result |
| --- | --- |
| `ls /sys/firmware/acpi/tables` from a root adb (one-shot TWRP boot) | `No such file or directory`; `/sys/firmware` has only `devicetree` and `fdt` |
| vendor boot mode | device-tree boot: `androidboot.dtbo_idx=26`, `androidboot.dtb_idx=0` in the real `bootargs` |
| `xbl_a` (8 MiB, sha256 `14ef0bd6...`) for ACPI signatures `DSDT`, `APIC`, `FACP`, `GTDT`, `IORT`, `MCFG`, `PPTT`, `DBG2` | zero occurrences of each; the volume has no ACPI table at all |
| partitions named `sdt`, `acpi`, `toolsfv` | none exist in this board's GPT |

So the shipped firmware is a DT-only Android boot: it never produces a DSDT to dump. The table has
to be **authored for odin from this unit's own applied device tree** (`facts/odin-fdt.dts`, read
off the running board), starting from the published `DSDT_Minimal.asl` and adding the peripherals
odin actually has - the same construction the sibling boards used before their dumps existed. That
changes the boundary statement above: the DSDT is board description this port writes, not a vendor
blob it extracts, which is also why nothing about it may be copied from venus.

Then decompile it for review and keep both files, the way the sibling device does:

```sh
iasl -d odin/DSDT.aml            # -> Decompiled/DSDT.dsl; iasl is brew install acpica
iasl -sa odin/Decompiled/DSDT.dsl  # recompiling must reproduce a table with the same checksum
```

## Cross-check performed against the sibling SM8350 table

`venus/Decompiled/DSDT.dsl` (926 KB, dumped from that unit's firmware) was parsed and compared with
the register map this port derived from the vendor device tree. Nine devices overlap, and every
address that appears in both views agrees:

| ACPI device | `_HID` | window in the table | this port's value | |
| --- | --- | --- | --- | --- |
| `UFS0` | QCOM24A5 | `0x01d84000 +0x1c000` | host `0x1d84000/0x3000`, ICE `0x1d88000/0x8000`, HWKM `0x1d90000/0x9000` | agrees; the table merges all three into one block |
| `MMU0` | QCOM1A09 | `0x15000000 +0x100000` | apps SMMU `0x15000000/0x100000` | agrees, tuple for tuple |
| `MMU1` | QCOM1A09 | `0x03da0000 +0x20000` | kgsl SMMU `0x3da0000` | agrees |
| `UARD` | QCOM1A16 | `0x0098c000 +0x4000` | debug UART `0x98c000`, taken from the vendor `bootargs` earlycon | agrees; two independent sources |
| `GPU0` | QCOM1A36 | `0x00ae00000 +0x200000` | `mdss_mdp` `0xae00000/0x84000` | agrees, merged |
| `MON0` | (ten windows) | `0x03d00000 +0x3f010`, `0x03d60000 +0x3f000`, `0x03d90000 +0x9000`, `0x03de0000 +0x10000` | `gfx 0x3d00000/0x40000`, `0x3d61000`, `0x3de0000` and GPU_CC `0x3d90000` | agrees; one device covers all four |
| GENI wrappers | QCOM1A8B / QCOM1A8C | `0x0a600000 +0x100000`, `0x0a800000 +0x100000` | SE11 `0xa8c000` sits inside the second block; wrapper `qupv3_1` at `0xac0000` | agrees, merged per 1 MB block |
| GPI DMA | QCOM1A88 | `0x00904000`, `0x00a04000`, `0x00804000`, each `+0x50000` | `gpi_dma1 0xa00000/0x60000` | **offsets differ**; the table starts each block 4 KB later |
| GPIO | QCOM1A0C | `0x0f100000 +0x300000` | pinctrl node `0xf000000`, per-pin block `REG_BASE 0x100000` | **the table describes the pin block, not the node** |

Two conclusions the port acts on:

1. **ACPI merges, the device tree separates.** The firmware exposes one window per functional block
   (`0x1c000` for all of UFS, `0x100000` per GENI wrapper). The ADT export inherits the device tree's
   per-function tuples, so an ADT-to-ACPI comparison must be done on *coverage*, not equality. The
   alignment check for odin is therefore: every address the ADT exports must fall inside a window the
   table declares, and the merged window must not reach into a region the memory map reserves.
`MON0` covering `0x3d90000` matters for more than tidiness: that is the GPU clock controller this
port addresses as `OG_GPU_CC_BASE`, and it is inside the graphics device's window rather than the
GCC's, which is why the GPU power domains (`0x3d9100c`, `0x3d9106c`) are not reachable through the
GCC mapping at all.

2. **The TLMM question is now a named, checkable item rather than a suspicion.** The GPIO device in
   the sibling table is at `0xf100000`, which is exactly where this port places the *per-pin register
   block* (`node base 0xf000000 + REG_BASE 0x100000`), not the node itself. So the SM8550/SM8350
   difference recorded in `UniXNU-odin/FACTS.md` needs re-reading against that distinction before the
   firmware's pin programming is switched on: `tb_tlmm_ctl()` is offset-based on purpose, and
   `OdinBoardTests.c` pins the arithmetic shape rather than the absolute numbers for exactly this
   reason. odin's own dumped table settles it.

The GPI DMA difference does not affect the touch path: this board drives the serial engine in polled
FIFO mode, and the GPI DMA phandles are unused (`FACTS.md`, "FocalTech protocol").

## Why there is no odin DSDT in this repository

A `.aml` is a firmware artifact of one unit. It cannot be regenerated from the device tree, and it
must not be committed here for the same reason `Binaries/odin` is not: extracted vendor firmware
stays out of these repositories. What is committed is the manifest, the placement, the procedure and
the checks that make the dumped table verifiable instead of trusted.
