# odin delta against the venus port

Mi MIX 4 (`odin`) and Mi 11 (`venus`) share the SM8350 family, so venus is the base and this
file lists only what differs and what is still missing. The `.dsc` and `MemoryMapLib` here are
complete; the remaining files are described as exact deltas rather than invented.

## Already written here

| File | Basis |
| --- | --- |
| `odinPkg/odin.dsc` | full file, modelled on `venusPkg/venus.dsc`, with odin values |
| `odinPkg/Library/MemoryMapLib/{MemoryMapLib.c,.inf}` | full file, venus map plus the odin splash region and the flagged modem conflict |

Board-specific values that changed from venus:

| Item | venus | odin | Source |
| --- | --- | --- | --- |
| `SOC_TYPE` | 0 (SM8350) | **2 (SM8350-AC)** | 888+ is the Plus variant; the mapping is documented in venus.dsc itself |
| `PcdFrameBufferWidth/Height` | 1440x3200 | **1080x2400** | `display/dsi-panel-k8-42-02-0a-dsc-cmd.dtsi:52-53` |
| Display reserved region | 0xE2A00000/0x2400000 | **0xEA600000/0x2300000** | `lahaina.dtsi:484-487` |
| SMBIOS model / retail | Mi 11 / venus | Mi MIX 4 / odin | vendor identity; retail SKU still required |
| Platform name, GUID, output dir, FDF path | venus | odin | new GUID 186335EA-CEB0-4FBC-9604-FE6EDFC62C67 |

## Deltas that must be applied in the base checkout (not written blind)

These files were read only partially, so copying them here would be guesswork. Each item says
what to change once the file is in front of you.

1. **`odin.fdf`** — copy `venusPkg/venus.fdf` unchanged except: the FV file entries that point
   at `Binaries/venus/...` become `Binaries/odin/...`, and `Include/RAW.inc` is included where
   venus includes it. `FD_BASE`, `FD_SIZE` and `FD_BLOCKS` come from the base repo's SoC config
   for lahaina; nothing board-specific belongs in them.
2. **`DeviceBuild.py`** — copy `venusPkg/DeviceBuild.py` and change `CommonPlatform.PackagesSupported`
   to `("odinPkg")`, the `Scopes` tuple `venus` to `odin`, and any `Binaries/venus` raw-file path.
   Everything else (submodules, PackagesPath, targets) is SoC-level and stays.
3. **`Library/ConfigurationMapLib/`** — copy venus's. The entries are SoC-level (IMEM base,
   dload cookie, core count, UFS IOC, EUD address). Two must be checked against odin before the
   first boot: the SDCC GPIO config words (odin has no SD slot wired the same way as venus,
   confirm or set both to the values odin's own pinctrl uses) and `EnableUfsIOC` (odin is UFS 3.1
   with an ICE window at 0x1d88000, so inline crypto stays enabled only if the keys survive).
4. **`Include/RAW.inc`** — venus's file lists panel XML blobs by name. odin needs its own
   `Panel_k8_42_02_0a_dsc_*.xml` set generated from the vendor panel description before
   `USE_CUSTOM_DISPLAY_DRIVER` can become 1. Until then keep the flag at 0 as set in `odin.dsc`.
   Known panel facts for that generation step, all quoted: DSC 1.1, slice 1080x12, 2 slices per
   packet, 10 bpc, 8 bpp output, 24 bpp panel, burst mode, command mode, porches at 60 Hz
   40/20/10/2000/2704/2 with bit-clock 1100000000, 90 Hz and 120 Hz changing only v-back and
   v-front porch, topology 1 1 1, TE on gpio 82, reset on gpio 24, backlight over DCS 0x51 in
   the range 2..4095.
5. **`odin/AcpiTables.inf`** (referenced from `odin.dsc` `[Components]`) — generate from
   `Silicium-ACPI/Platforms/Xiaomi`, with the interrupt controller, UFS, GPU/GMU, SMMU, GENI and
   PCIe descriptions matching `../UniXNU-sm8350-common/dts/sm8350.dtsi`. The ADT side of the same
   facts is already validated, so keep the two in step and change only one at a time.
6. **`Drivers/` — the touch stack lives in firmware.** The kernel cannot be handed the SE11
   register window through `/arm-io` (the window base aligns down to 16 MiB and must stay
   non-zero, and SE11 is at 0xa8c000), so the FocalTech protocol runs here: reuse `QcomGeniSpi`
   (`geni_spi_read_info/init/setup/set_clock/transfer`, callbacks `se.rd/wr/delay_us` and the
   wrapper read-only io), add a Fts protocol module, and take the board constants from
   `../../UniXNU-odin/package/OdinTouchBoard.h`. The kernel side then only consumes HID reports.

## Blockers to resolve before the first flash

- ~~Modem PIL versus DXE heap~~ closed: different lifetimes, see the header comment in
  `Library/MemoryMapLib/MemoryMapLib.c` and the checked region list in
  `../../../UniXNU-odin/package/OdinReservations.h`. What is genuinely still needed is the real
  DRAM size for the SKU, because the ADT takes exactly one contiguous memory range.
- `PcdSmbiosSystemRetailSku` and the TLMM base convention: the vendor DT names the pin controller
  `pinctrl@f000000` while the inherited map describes west/south/north banks at 0xf100000,
  0xf500000 and 0xf900000. Which range the driver must map comes from the pin controller
  description, not from the map file.
- The retail firmware archive URL and hashes for `board.toml` `[firmware.image]`.
