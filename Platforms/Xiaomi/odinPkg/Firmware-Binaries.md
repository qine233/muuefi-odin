# Firmware binary boundary

| Item | Policy |
| --- | --- |
| Published here | EDK II source, INF wrappers, manifests, ACPI source/table, BootShim and packaging scripts |
| Not published | `Binaries/odin`, vendor EFI modules, panel XML, vendor configuration files, firmware images, logs, keys and device backups |
| Reason | Vendor firmware bytes are extracted from the reference device and are not covered by this repository's source license |
| Build requirement | A populated Mu-Silicium workspace and a local `Binaries/odin` generated from the owner's device |

## Vendor input location

| Input | Source | Notes |
| --- | --- | --- |
| UEFI DXE modules | EDK II FFS2 volume in `xbl_a` at offset `0x93000`, 2,564,096 bytes | Contains SEC, DXE core, nested compressed volumes, 91 DXE drivers and 51 freeform files |
| AArch64 module wrappers | Same volume | Import produced 94 AArch64 modules with stock `FILE_GUID` values |
| Panel description | Same volume, freeform GUID `6FF4EF1B-166B-4D80-B27D-4A31E6D3B298` | Authoritative copy matches odin's applied device tree |
| `uefipil.cfg`, `QcomChargerCfg.cfg`, `SecParti.cfg`, `BATTERY.PROVISION` | Same volume | Listed by `Include/RAW.inc` |
| `abl_a` | 2 MiB partition | Contains an LZMA `LinuxLoader`, not the DXE driver set |

## Extraction workflow

| Step | Action |
| --- | --- |
| 1 | Read `xbl_a` from the owner's device without modifying partitions |
| 2 | Parse the firmware volume at offset `0x93000` |
| 3 | Extract only AArch64 modules and required raw files |
| 4 | Generate one `.inf` wrapper per module using its stock `FILE_GUID` |
| 5 | Place the result under `Binaries/odin` in the Mu-Silicium workspace |
| 6 | Build; never add the generated directory to Git |

The extraction tooling used for this port pins LongSoft `UEFIExtract` AArch64 build SHA-256 `f3c5ca9402df3c14b28242dcd04b527791a12c1c0bf3c1cbbb3d1a0445168ec5`.

## Active manifest coverage

| Manifest | Coverage |
| --- | --- |
| `Include/APRIORI.inc` | 74 active entries; all are also present in `Include/DXE.inc` |
| `Include/DXE.inc` | Full active DXE list, including conditional display entries |
| `Include/RAW.inc` | Panel and vendor raw-file entries |
| `Binaries/odin` | Generated locally; required for the vendor paths above |

## DSDT status

| Item | Status |
| --- | --- |
| Vendor DSDT dump | Not available; the shipped firmware is device-tree boot |
| `ACPI/Platforms/Xiaomi/odin/DSDT.asl` | Authored board description |
| `ACPI/Platforms/Xiaomi/odin/DSDT.aml` | Compiled from the committed ASL and included in the repository |
| SoC tables | Supplied by the pinned Silicium-ACPI submodule |
