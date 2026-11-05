# What this package cannot build without: `Binaries/odin`

`Include/APRIORI.inc` and `Include/DXE.inc` are lists of Qualcomm DXE drivers loaded in the
platform's early order. Every entry points at `Binaries/odin/QcomPkg/Drivers/...`, and that
directory is in no repository — those drivers come out of the device's own stock UEFI firmware.

This is the same shape every other package in the tree has (venus ships `Binaries/venus`, sheng
ships `Binaries/sheng`), so it is not a gap in this port: it is the boundary between describing a
board and owning its vendor firmware.

## Where the volume actually is on odin

The UEFI is in `xbl`, not `abl`. `abl_a` is 2 MiB whose single firmware volume carries one
LZMA-compressed `LinuxLoader` and no DXE driver at all; `xbl_a` is 8 MiB and holds one EDK II
FFS2 volume at offset 0x93000, 2564096 bytes, containing the SEC core, the DXE core, two nested
volumes (GUID-defined sections compressed with gzip under GUID `e91f301d-79be-5343-91c2-d23bc959ae0c`),
91 DXE drivers and 51 freeform files.

The device repository's `scripts/import-odin-uefi.py` does the extraction, against an image you
dumped read-only from your own unit:

```sh
adb exec-out 'dd if=/dev/block/by-name/xbl_a bs=1048576 2>/dev/null' > facts/xbl_a.img
UNIXNU_UEFI=../uefi-odin python3 ../UniXNU-odin/scripts/import-odin-uefi.py --image facts/xbl_a.img
# import: firmware volume at 0x93000, 2564096 bytes -> build/odin-uefi/uefi.fv
# import: 94 AArch64 modules; 51 raw files
# Binaries/odin <- build/odin-uefi/Binaries/odin
```

It uses the pinned LongSoft `UEFIExtract` A76 build (SHA-256 `f3c5ca9402df3c14b28242dcd04b527791a12c1c0bf3c1cbbb3d1a0445168ec5`,
the same build and hash the sheng importer pins), refuses any module that is not AArch64, and
writes one `.inf` per module with the `FILE_GUID` the stock volume already gives it, so the FDF
describes this board's firmware rather than an invented one.

## What is required

| Item | Where it comes from | Status |
| --- | --- | --- |
| `Binaries/odin/{QcomPkg,MdeModulePkg,ArmPkg,EmbeddedPkg,FatPkg,MiPkg}/**/*.inf` + `.efi` | the volume in `xbl_a`, via `import-odin-uefi.py` | generated: 94 modules, and all 99 `Binaries/odin` references in `DXE.inc` and `APRIORI.inc` resolve |
| `Binaries/odin/RawFiles/Panel_K8_42_02_0a_amoled_dsc_cmd.xml` | same volume, freeform GUID `6FF4EF1B-166B-4D80-B27D-4A31E6D3B298` | extracted; listed in `Include/RAW.inc` under `USE_CUSTOM_DISPLAY_DRIVER` |
| `Binaries/odin/RawFiles/{uefipil,QcomChargerCfg,SecParti}.cfg`, `BATTERY.PROVISION` | same volume; GUIDs identical to the venus package's `RAW.inc` | extracted and listed |
| `odin/DSDT.aml` | this unit's running firmware, not the volume | still open; see [ACPI/README.md](../../ACPI/README.md) |
| Mu-Silicium checkout inputs: `Resources/Configs/odin.toml`, `BootShim/BootShim.S`, `Resources/Scripts/mkbootimg.py`, `[firmware] submodules` and `patches` | the Mu tree this package is placed into | written: the first two code files are vendored byte-for-byte from `UniXNU/uefi-sheng@66421cb7bb5694843aec8de1ca3d1de4c20cca38` (`e3c053fe…`, `55037fd1…`), `odin.toml` carries this board's own `0x9FD00000 / 0x200000`, and `board.toml` declares the four submodules, the inherited `Gic-Spurious.patch` and twelve package paths. Only the Mu tree itself still has to be placed around `Platforms/Xiaomi/odinPkg` |
| partition images for `bootimg` assembly | the retail fastboot package | `scripts/download-odin-firmware.py` and `scripts/extract-odin-firmware.py` implement the documented download/extract/delete half; `[firmware.image]` stays unset until a URL and MD5 are confirmed, and both scripts report that and skip while `facts/` already matches `proprietary-files.txt` |

Keep all of it out of any repository. The extraction is done against a device you own; the
result is used to build firmware for that device, and redistribution of the vendor binaries is
not permitted by their licence — the same position the base tree takes. `/Binaries/` is ignored.

## Two descriptions of the same panel

`xbl_a` carries two k8 panel descriptions. The freeform file inside the volume — the one
`DisplayDxe` reads, and the one `RAW.inc` points at — agrees with this board's applied device
tree: 1080x2400, vertical porch 2000/2704/2 at 60 Hz, DSC 1.1 slice 1080x12, one slice per
packet, profile 8, 1100000000 bit-clock, 4 lanes. A second, single-line copy sits in the ELF's
data area with slice height 40, profile 4 and porches 20/8, matching no odin timing. The volume
copy is authoritative.

## Consequence for this port

Everything that does not need those binaries is written and checked here: the DSC values, the
memory map, the configuration map, the build settings, and the panel facts. What is left before a
firmware image exists is the Mu-Silicium checkout around this package, the DSDT from this unit,
and the pinned retail archive that lets an unattended run fetch the inputs by itself.
