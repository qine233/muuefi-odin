# odin delta against the venus port

Mi MIX 4 (`odin`) and Mi 11 (`venus`) share the SM8350 family, so venus is the base and this
file lists only what differs and what is still missing. Every file the base checkout needs is
present; what remains is the unit's own firmware and the panel XML set.

## Already written here

| File | Basis |
| --- | --- |
| `odinPkg/odin.dsc` | full file, modelled on `venusPkg/venus.dsc`, with odin values |
| `odinPkg/odin.fdf` | `venusPkg/venus.fdf` with only the package and ACPI names changed |
| `odinPkg/DeviceBuild.py` | `venusPkg/DeviceBuild.py` with every `venus` renamed to `odin`; no other change |
| `odinPkg/Library/MemoryMapLib/{MemoryMapLib.c,.inf}` | full file, venus map plus the odin splash region and the flagged modem conflict |
| `odinPkg/Library/ConfigurationMapLib/{ConfigurationMapLib.c,.inf}` | venus's SoC-level entries, with the two odin checks marked inline |
| `odinPkg/Include/{APRIORI,DXE,RAW}.inc` | driver order and raw-file manifest, paths under `Binaries/odin` |

Board-specific values that changed from venus:

| Item | venus | odin | Source |
| --- | --- | --- | --- |
| `SOC_TYPE` | 0 (SM8350) | **2 (SM8350-AC)** | 888+ is the Plus variant; the mapping is documented in venus.dsc itself |
| `PcdFrameBufferWidth/Height` | 1440x3200 | **1080x2400** | `display/dsi-panel-k8-42-02-0a-dsc-cmd.dtsi:52-53` |
| Display reserved region | 0xE2A00000/0x2400000 | **0xEA600000/0x2300000** | `lahaina.dtsi:484-487` |
| SMBIOS model / retail | Mi 11 / venus | Mi MIX 4 / odin | vendor identity; retail SKU still required |
| Platform name, GUID, output dir, FDF path | venus | odin | new GUID 186335EA-CEB0-4FBC-9604-FE6EDFC62C67 |

## What still has to land before the first flash

1. **`Include/RAW.inc` panel XML set.** venus's file lists blobs by name; odin needs its own
   `Panel_k8_42_02_0a_dsc_*.xml` set generated from the vendor panel description before
   `USE_CUSTOM_DISPLAY_DRIVER` can become 1. Until then the flag stays 0 as set in `odin.dsc`.
   Known panel facts for that generation step, all quoted: DSC 1.1, slice 1080x12, 2 slices per
   packet, 10 bpc, 8 bpp output, 24 bpp panel, burst mode, command mode, porches at 60 Hz
   40/20/10/2000/2704/2 with bit-clock 1100000000, 90 Hz and 120 Hz changing only v-back and
   v-front porch, topology 1 1 1, TE on gpio 82, reset on gpio 24, backlight over DCS 0x51 in
   the range 2..4095.
2. **`odin/AcpiTables.inf`** is written; the table it names, `odin/DSDT.aml`, comes only from this
   unit. Procedure: [ACPI/README.md](../../ACPI/README.md). The SoC-level tables come from the
   pinned Silicium-ACPI submodule unchanged.
3. **`Binaries/odin/`** — the vendor DXE drivers listed by `Include/APRIORI.inc` and `DXE.inc`.
   Extracted from this unit's stock firmware, never committed: see
   [Firmware-Binaries.md](Firmware-Binaries.md).
4. **Retail SKU** for `PcdSmbiosSystemRetailSku` (`odin.dsc`). `ro.boot.hardware.sku` from the
   device fills it.
5. **`Drivers/` — the touch stack lives in firmware.** The kernel cannot be handed the SE11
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
