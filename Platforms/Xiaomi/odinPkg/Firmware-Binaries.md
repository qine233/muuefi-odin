# What this package cannot build without: `Binaries/odin`

`Include/APRIORI.inc` and `Include/DXE.inc` are lists of Qualcomm DXE drivers loaded in the
platform's early order. Every entry points at `Binaries/odin/QcomPkg/Drivers/...`, and that
directory is in no repository — those drivers come out of the device's own stock UEFI firmware.

This is the same shape every other package in the tree has (venus ships `Binaries/venus`, sheng
ships `Binaries/sheng`), so it is not a gap in this port: it is the boundary between describing a
board and owning its vendor firmware.

## What is required

| Item | Where it comes from | Notes |
| --- | --- | --- |
| `Binaries/odin/QcomPkg/Drivers/*.inf` (Env, Smem, DALSYS, HWIO, ChipInfo, PlatformInfo, ProjectInfo, HALIOMMU, ULog, CmdDb, PwrUtils, Npa, Rpmh, Vcs, Clock, ICB, ShmBridgeLA, ScmLA, TLMM, I2C, ...) | extracted from MIX 4's stock UEFI/FV | the list above is quoted from the venus package's APRIORI ordering, which this port renamed; the real set is whatever odin's own firmware volume contains |
| `Binaries/odin/RawFiles/*.xml` | generated from the vendor panel description | see `Include/RAW.inc` for the verified values |
| partition images for `bootimg` assembly | the retail fastboot package | `board.toml` `[firmware.image]` stays unset until the URL and hashes are recorded |

Keep all of it out of any repository. The extraction is done against a device you own; the
result is used to build firmware for that device, and redistribution of the vendor binaries is
not permitted by their licence — the same position the base tree takes.

## Consequence for this port

Everything that does not need those binaries is written and checked here: the DSC values, the
memory map, the configuration map, the build settings, and the panel facts. Firmware compilation
and first boot stay blocked until this directory exists, so the next engineering effort is
better spent on the operating-system side (`UFS transport`, `Sm8350Platform`, the HID front end),
none of which depends on it.
