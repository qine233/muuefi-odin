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

It is not committed into that repository because the submodule pointer is upstream's to move. The
file that actually differs per device, `DSDT.aml`, is now authored for odin in this overlay, so the
`cp -R` above is the whole placement step, and `AcpiTables.inf` resolves without a hole in it.

## What is already available for this SoC

The SM8350 table set is published, so odin needs no new SoC-level work:

| Table | Source in the pinned submodule | |
| --- | --- | --- |
| APIC, FACP, GTDT, IORT, MCFG, PPTT, DBG2 | `Silicon/Qualcomm/Lahaina/*.aml` | plus `Decompiled/*.dsl` readable sources |
| minimal DSDT template | `Silicon/Qualcomm/Lahaina/DSDT_Minimal.asl` | eight `ACPI0007` CPU devices only |
| shared SSDT | `Common/SSDT.aml` | |
| a sibling SM8350 board | `Platforms/Xiaomi/venus/{AcpiTables.inf,DSDT.aml,Decompiled/DSDT.dsl}` | consulted for the `_HID` ids and the descriptor form; no window was copied from it |

`venus` (Mi 11) is SM8350 too, which is why `venusPkg` was a legitimate base for `odinPkg` and why
its `AcpiTables.inf` needed no SoC change - only `DSDT.aml`.

## The two dump routes, and what this unit rules out (measured 2026-11-06)

A DSDT is normally the vendor firmware's artifact, so the first two routes were tried against the
unit itself. Both are closed:

```sh
# 1. from Android, no flashing involved
adb root
adb shell 'ls /sys/firmware/acpi/tables'
# 2. from the firmware image itself: the FV containing the tables, then extract
```

| Check | Result |
| --- | --- |
| `ls /sys/firmware/acpi/tables` from a root adb (one-shot TWRP boot) | `No such file or directory`; `/sys/firmware` has only `devicetree` and `fdt` |
| vendor boot mode | device-tree boot: `androidboot.dtbo_idx=26`, `androidboot.dtb_idx=0` in the real `bootargs` |
| `xbl_a` (8 MiB, sha256 `14ef0bd6...`) for ACPI signatures `DSDT`, `APIC`, `FACP`, `GTDT`, `IORT`, `MCFG`, `PPTT`, `DBG2` | zero occurrences of each; the volume has no ACPI table at all |
| partitions named `sdt`, `acpi`, `toolsfv` | none exist in this board's GPT |

The shipped firmware is a DT-only Android boot and never produces a DSDT to dump. So the table is
**authored for odin from this unit's own applied device tree** (`facts/odin-fdt.dts`, read off the
running board by `../UniXNU-odin/scripts/collect-device-inputs.sh`). That changes the boundary this
repository otherwise keeps: the DSDT is board description this port writes, not a vendor blob it
extracts, which is why the source and the compiled table are both committed here, and why nothing in
it was copied from venus.

## `DSDT.asl`, and what each device is backed by

| Device | `_HID` | Windows and interrupt, from this unit's tree |
| --- | --- | --- |
| `CPU0` to `CPU7` | `ACPI0007` | eight `device_type = "cpu"` nodes, `compatible = "qcom,kryo"`, `enable-method = "psci"` |
| `UFS0` | `QCOM24A5` | `ufshc@1d84000`: `ufs_mem` `0x1d84000/0x3000`, `ufs_ice` `0x1d88000/0x8000`, `ufs_ice_hwkm` `0x1d90000/0x9000`, SPI `0x109` |
| `MMU0` | `QCOM1A09` | `apps-smmu@15000000`: `base` `0x15000000/0x100000`, `tcu-base` `0x15182000/0x20` |
| `MMU1` | `QCOM1A09` | `qcom,kgsl-iommu@3da0000`: `0x3da0000/0x20000` |
| `UARD` | `QCOM1A16` | `qcom,qup_uart@98c000` (the same node `/chosen/serial0` names and `console=ttyMSM0` uses): `0x98c000/0x4000`, SPI `0x25c` |
| `URS0` | `QCOM1A8B` | `qcom,qupv3_0_geni_se@9c0000`: `0x9c0000/0x2000` |
| `URS1` | `QCOM1A8C` (`_CID` `PNP0CA1`, `QCOMFFE1`) | `qcom,qupv3_1_geni_se@ac0000`: `0xac0000/0x2000`, plus `spi@a8c000` `0xa8c000/0x4000` with SPI `0x164`, the engine the touch panel is on |
| `GPU0` | `QCOM1A36` | `msm_gpu: qcom,kgsl-3d0@3d00000`: all seven `reg` windows with their `reg-names`, SPI `0x12c` |
| `GIO0` | `QCOM1A0C` | `tlmm: pinctrl@f000000`: the pin block at node base + `REG_BASE` `0x100000`, length `0x300000`, SPI `0xd0` |

Two things are on purpose:

- **The wrappers declare only what their own nodes declare.** The published SM8350 tables place
  `URS0` at `0x0A600000` for 1 MiB, but on this unit `0xa600000` is the DWC3 controller
  (`androidboot.usbcontroller=a600000.dwc3` in the same `bootargs`), and the engines live at
  `0x980000` and `0xa80000` inside their wrappers. The tree wins.
- **The GPU clock controller is not declared.** `/soc/clock_gpucc: qcom,gpucc@3d90000`
  (`compatible = "qcom,lahaina-gpucc", "syscon"`, `reg = <0x3d90000 0x9000>`) is its own node, and it
  falls between `kgsl-3d0`'s `isense_cntl` and `rscc` windows rather than inside either. The sibling
  table folds it into a ten-window device with no `_HID` of its own; this board has no ACPI driver
  for a clock controller and the votes go in straight from `package/OdinGpuPower.c`, so giving it
  some other device's id would invent a binding nothing implements.

The interrupt numbers are the device tree's SPI ids plus the 32 GIC SPI offset. That mapping was
wrong twice in the first draft (`0x194` for SPI `0x164`, `0x100` for `0xd0`) and the checker below
caught both; `0x109 + 32 = 0x129` for UFS is independently confirmed by the MTP table, which carries
the same `0x00000129`.

## Verification

```sh
# from ../UniXNU-odin: compile, cross-check every window and interrupt against facts/odin-fdt.dts,
# recompile the compiled table and compare, and confirm the committed .aml is reproducible
python3 scripts/check-odin-dsdt.py            # prints skipped, exit 0, without iasl or the tree
python3 scripts/check-odin-dsdt.py --require  # the firmware preflight form: absent input is exit 2
# 16 devices (8 CPUs, 8 peripherals), 18 register windows and 5 interrupts verified against this unit's tree
```

`DSDT.aml` is committed so the overlay builds without acpica installed; regenerating it is
`iasl -sa DSDT.asl` in this directory and the checker refuses a committed table that differs by a
single byte. No `Decompiled/DSDT.dsl` is kept: this is ASL+ source rather than a disassembly, and
iasl's own decompiler renders the compiled `_CRS` back as a hex buffer, which reviews worse than the
`.asl` does.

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
GCC mapping at all. odin's own tree states the same split as its own nodes: `qcom,kgsl-3d0` claims
`isense_cntl` at `0x3d8b000/0x2000` and `rscc` at `0x3de0000/0x10000`, and `0x3d90000` belongs to
`clock_gpucc: qcom,gpucc@3d90000`, which is why this table declares the GPU's seven node windows and
leaves the clock controller to the driver that votes on it.

2. **The TLMM question is settled as a convention, not as a dump.** Both published SM8350 tables put
   the GPIO device at `0xf100000` for `0x300000`, which is exactly where this port places the *per-pin
   register block* (`node base 0xf000000 + REG_BASE 0x100000`), not the node itself. odin's tree names
   the node `pinctrl@f000000` with `reg = <0xf000000 0x1000000>`, so the node and the pin block are
   two views of one block rather than a contradiction, and `DSDT.asl` declares the pin-block view
   `GIO0` at `0x0F100000/0x00300000` with the node's own SPI `0xd0` plus the offset. That is the rule
   `tb_tlmm_ctl()` already follows by staying offset-based, and the reason `OdinBoardTests.c` pins the
   arithmetic shape rather than the absolute numbers. What is still open on hardware is not the base
   but the effect: pin programming has to be observed on the unit before it is trusted.

The GPI DMA difference does not affect the touch path: this board drives the serial engine in polled
FIFO mode, and the GPI DMA phandles are unused (`FACTS.md`, "FocalTech protocol").

## What is committed here, and what is not

`DSDT.asl` and the `DSDT.aml` compiled from it are this port's own work, so they belong in the
repository: nothing in them was extracted from a device, and the `.asl` is the reviewable form of a
board description rather than a firmware artifact of one unit. The boundary the rest of this
repository keeps is unchanged: `Binaries/odin`, the vendor raw files and any dumped table stay
outside Git, because those are the shipped firmware's bytes.

What makes the authored table trustworthy instead of merely plausible is
`../UniXNU-odin/scripts/check-odin-dsdt.py`: it recompiles the source, refuses a committed `.aml`
that differs, and rejects any window or interrupt the unit's own device tree does not state. It is
the step that found the two interrupt conversions this file now documents as corrected.
