# uefi-odin

UEFI firmware platform package for the **Xiaomi Mi MIX 4** (`odin`, SM8350-AC / Snapdragon
888+), for the [UniXNU](https://unixnu.com) stack. It is a board package that lives inside a
checkout of the Mu-Silicium based firmware tree (`uefi-sheng` layout: `Mu_Basecore`, `Silicon/
Qualcomm`, `Silicon/Silicium`, `BootShim`, `build_uefi.py`), adding one platform:

```
Platforms/Xiaomi/odinPkg/
  odin.dsc
  odin.fdf                 (delta from venusPkg/venus.fdf, see PORTING-odin.md)
  DeviceBuild.py           (delta from venusPkg/DeviceBuild.py)
  PORTING-odin.md          (what changed from venus, and what is still missing)
  Include/
  Library/MemoryMapLib/    (complete, written)
  Library/ConfigurationMapLib/  (delta described in PORTING-odin.md)
```

## Why venus is the base

Mi 11 (`venus`) is SM8350 and already has a working platform package upstream: same
`LahainaPkg/LahainaPkg.dsc.inc`, same register map, same PEI layout. Mi MIX 4 is the
SM8350-**AC** variant, so `SOC_TYPE = 2`, and only the panel geometry, the display reservation,
the SMBIOS strings and the touch stack are board-specific. Those differences, each with its
vendor source citation, are listed in `Platforms/Xiaomi/odinPkg/PORTING-odin.md`.

## Board facts this package depends on

| Fact | Value | Quoted from |
| --- | --- | --- |
| SoC | SM8350-AC, 8 cores, affinity 0x0..0x700 | `lahaina.dtsi:63-207` |
| DRAM base | 0x80000000 (HYP reservation at the same address) | `lahaina.dtsi:298-300` |
| Panel | 1080x2400, DSC 1.1, command mode, 60/90/120 Hz | `display/dsi-panel-k8-42-02-0a-dsc-cmd.dtsi:52-60,244-251` |
| Continuous splash | 0xea600000 size 0x2300000 (three RGBA frames fit) | `lahaina.dtsi:484-487` |
| UFS host | 0x1d84000 plus ICE 0x1d88000 and HWKM 0x1d90000 | `lahaina.dtsi:3038-3043` |
| Touch bus | FocalTech on GENI SE11 SPI, 0xa8c000/0x4000, GIC_SPI 356 | `lahaina-qupv3.dtsi:570-589`, `odin-sm8350.dtsi:81-112` |
| GPU | Adreno 660, chipid 0x06060000, GMU at 0x3d6a000, ZAP `a660_zap` | `lahaina-gpu.dtsi` |
| Wi-Fi | `qcom,cnss-qca6490` on PCIe0 | `lahaina.dtsi:4994-5026` |

The matching device-side description is
[`UniXNU-sm8350-common/dts/sm8350.dtsi`](../UniXNU-sm8350-common/dts/sm8350.dtsi) and the board
record is [`UniXNU-odin/FACTS.md`](../UniXNU-odin/FACTS.md). Keep the three in step: the memory
map, the ADT arm-io window and the ACPI tables describe the same hardware and drift is the most
likely source of a silent failure.

## Build

From a base firmware checkout that has this directory as `Platforms/Xiaomi/odinPkg`:

```sh
python3 setup_env.sh
python3 build_uefi.py -p odinPkg -t RELEASE     # exact flags: confirm against the base repo
```

The output consumed by UniXNU is `Build/odinPkg/RELEASE_CLANGPDB/FV/SILICIUM_UEFI.fd`, which is
what `board.toml` `[firmware] fd` points at. Flashing and bring-up are covered by the UniXNU
docs ([firmware integration](https://unixnu.com/porting/uefi-firmware),
[bring-up](https://unixnu.com/porting/bring-up)) and must not be attempted before the blockers
listed in `PORTING-odin.md` are closed.

## Status

Platform package authored for the parts that are evidenced. Not yet buildable: `odin.fdf`,
`DeviceBuild.py` and `ConfigurationMapLib` are described as deltas rather than copied blind, the
panel XML set does not exist yet, and the modem PIL reservation conflict is unresolved. Nothing
here has been compiled or flashed.
