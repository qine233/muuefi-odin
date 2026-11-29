# odin ACPI tables

| Item | Value |
| --- | --- |
| Firmware reference | `INF RuleOverride = ACPITABLE odin/AcpiTables.inf`; Windows variant selects `odin-windows/AcpiTables.inf` |
| Overlay location | `ACPI/Platforms/Xiaomi/odin` |
| Optional Windows overlay | `ACPI/Platforms/Xiaomi/odin-windows` |
| Build switch | `USE_WINDOWS_ACPI = 0` by default; set to `1` for the Windows table set |
| Install location | `Silicium-ACPI/Platforms/Xiaomi/odin` |
| Pinned Silicium-ACPI commit | `2d465ad77c25de908f0ec7bdfcb57f865b61233c` |
| DSDT source | `DSDT.asl`, authored for odin |
| DSDT binary | `DSDT.aml`, compiled from the committed source |
| Vendor DSDT | Unavailable; the shipped firmware uses device-tree boot |

## Placement

| Step | Command |
| --- | --- |
| Clone the ACPI submodule | `git clone https://github.com/Project-Silicium/Silicium-ACPI.git` |
| Check out the pinned revision | `git -C Silicium-ACPI checkout 2d465ad77c25de908f0ec7bdfcb57f865b61233c` |
| Install the overlays | `cp -R muuefi-odin/ACPI/Platforms/Xiaomi/odin muuefi-odin/ACPI/Platforms/Xiaomi/odin-windows Silicium-ACPI/Platforms/Xiaomi/` |

## Windows table variant

| Item | State |
| --- | --- |
| Source | Published WOA-Project SM8350 tables |
| DSDT base | `DSDT_8350_MTP.aml`, unmodified |
| Status | First-pass SoC base; not yet a complete odin board description |
| Required work | Apply the odin values in `odin-windows/DSDT-DELTAS.md` to a recompilable DSDT |
| Runtime validation | Not yet established for odin display and touch |

## Available SM8350 tables

| Table | Source in Silicium-ACPI |
| --- | --- |
| APIC, FACP, GTDT, IORT, MCFG, PPTT, DBG2 | `Silicon/Qualcomm/Lahaina/` |
| Minimal DSDT template | `Silicon/Qualcomm/Lahaina/DSDT_Minimal.asl` |
| Shared SSDT | `Common/SSDT.aml` |
| Sibling board reference | `Platforms/Xiaomi/venus/` |

## Why the DSDT is authored

| Check | Result |
| --- | --- |
| `/sys/firmware/acpi/tables` on the reference device | Absent |
| Vendor boot mode | Device tree (`androidboot.dtbo_idx=26`, `androidboot.dtb_idx=0`) |
| ACPI signatures in `xbl_a` | No DSDT/APIC/FACP/GTDT/IORT/MCFG/PPTT/DBG2 occurrences |
| Partitions named `sdt`, `acpi`, `toolsfv` | Absent |
| Source used instead | Reference unit's applied device tree, captured read-only |

The committed DSDT is therefore a board description written by this port, not a vendor firmware artifact.

## Device map

| Device | `_HID` | Board evidence |
| --- | --- | --- |
| `CPU0`–`CPU7` | `ACPI0007` | Eight `qcom,kryo` CPU nodes, PSCI enable method |
| `UFS0` | `QCOM24A5` | `ufshc@1d84000`: host `0x1d84000/0x3000`, ICE `0x1d88000/0x8000`, HWKM `0x1d90000/0x9000`, SPI `0x109` |
| `MMU0` | `QCOM1A09` | `apps-smmu@15000000`: `0x15000000/0x100000`, TCU `0x15182000/0x20` |
| `MMU1` | `QCOM1A09` | `qcom,kgsl-iommu@3da0000`: `0x3da0000/0x20000` |
| `UARD` | `QCOM1A16` | `qcom,qup_uart@98c000`: `0x98c000/0x4000`, SPI `0x25c` |
| `URS0` | `QCOM1A8B` | `qupv3_0_geni_se@9c0000`: `0x9c0000/0x2000` |
| `URS1` | `QCOM1A8C` | `qupv3_1_geni_se@ac0000`: `0xac0000/0x2000`; touch SPI `0xa8c000/0x4000`, SPI `0x164` |
| `GPU0` | `QCOM1A36` | `msm_gpu@3d00000`, seven node windows, SPI `0x12c` |
| `GIO0` | `QCOM1A0C` | TLMM node `0xf000000/0x1000000`; ACPI pin block `0xf100000/0x300000`, SPI `0xd0` |

## Important conventions

| Convention | Decision |
| --- | --- |
| GENI wrapper versus engine | ACPI describes the wrapper; the touch driver addresses SE11 inside it |
| USB address collision | `0x0A600000` is DWC3 on odin, not a GENI wrapper |
| GPU clock controller | `0x3d90000/0x9000` is a separate node and is not folded into `GPU0` |
| Interrupt conversion | Device-tree SPI id plus the 32 GIC SPI offset |
| TLMM | ACPI declares the per-pin block at node base + `0x100000` |

## Verification

| Check | Command or method |
| --- | --- |
| Recompile DSDT | `iasl -sa ACPI/Platforms/Xiaomi/odin/DSDT.asl` |
| Compare committed table | Compare regenerated `DSDT.aml` byte-for-byte with the committed file |
| Firmware build | Build `odinPkg` with the ACPI overlay installed |
| Device-tree cross-check | Compare every `_CRS` window and interrupt with the reference applied device tree |

The source and compiled table are both committed so the overlay can build without `iasl`; regeneration remains available for review.
