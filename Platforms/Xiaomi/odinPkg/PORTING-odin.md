# odin platform porting notes

| Item | Value |
| --- | --- |
| Device | Xiaomi Mi MIX 4 (`odin`) |
| Silicon | SM8350-AC / Snapdragon 888+ |
| Base package | `venusPkg` (SM8350) |
| Active package | `Platforms/Xiaomi/odinPkg` |
| Default target | DEBUG / CLANGPDB / AARCH64 |
| Default display driver | `SimpleFbDxe` |

## Board deltas

| Item | venus baseline | odin |
| --- | --- | --- |
| `SOC_TYPE` | 0 | 2 (SM8350-AC) |
| Panel | 1440×3200 | 1080×2400 |
| Display reservation | `0xE2A00000 / 0x2400000` | `0xEA600000 / 0x2400000` |
| SMBIOS model | Mi 11 / venus | Mi MIX 4 / odin |
| Retail SKU | venus value | `2106118C` |
| Platform GUID | `03624C85-…` | `186335EA-CEB0-4FBC-9604-FE6EDFC62C67` |
| Touch initialization | not present | `OdinTouchInitDxe` |
| Hardware keys | not present | `OdinKeyInputDxe` |
| USB host handoff | vendor stack | vendor stack plus touch-driver DWC3/VBUS setup |

## Active firmware composition

| Layer | Components |
| --- | --- |
| Core | DxeMain, PCD, runtime, CPU, GIC, timer, metronome |
| Qualcomm platform | SMEM, DALSYS, HWIO, ChipInfo, PlatformInfo, ProjectInfo, IOMMU, ULog, CmdDb, power/rpmh/vcs, SCM/TZ, TLMM, I2C, SPMI, PMIC |
| Storage | DiskIo, Partition, English, Fat, UFS |
| Display | SimpleFbDxe by default; vendor DisplayDxe/CPR behind `USE_CUSTOM_DISPLAY_DRIVER=1` |
| USB | UsbPwrCtrl, UsbfnDwc3, XhciPciEmulation, XhciDxe, USB class drivers |
| Board drivers | `OdinKeyInputDxe`, `OdinTouchInitDxe` |
| ACPI | Default: Silicium-ACPI SM8350 tables plus this board's DSDT; optional `odin-windows` full table set via `USE_WINDOWS_ACPI=1` |

## Included but inactive

| Path | Default state | Reason |
| --- | --- | --- |
| `Drivers/OdinUsbHostDxe` | Not in DSC/APRIORI/DXE | Experimental host-mode and clock-prototype code |
| `Drivers/OdinBootMemoryDxe` | Not in DSC/APRIORI/DXE | Experimental GCD memory publisher |
| `Drivers/OdinBringupLog` | Not in DSC/APRIORI/DXE | Diagnostic file/NVRAM/panel logging with automatic reset |

These files are retained for review and bring-up work. Adding them to the default image requires a separate hardware-validation pass.

## Build and runtime status

| Check | Result |
| --- | --- |
| Package source inventory | Complete |
| APRIORI/DXE cross-check | All 74 active APRIORI entries are present in DXE |
| Local INF source paths | Resolve |
| DEBUG FD build | 2 MiB artifact produced |
| Windows boot | Reported working on the reference device |
| Touch | Reported working on the reference device |
| USB | Under active diagnosis |
| Key mapping | Compiled; no independent hardware validation recorded in this repository |
| New release device flash | Not performed during repository cleanup |
| Windows ACPI variant | Full SM8350 table set merged; first-pass MTP DSDT still needs the documented odin deltas |

## Known constraints

| Constraint | Impact |
| --- | --- |
| Vendor modules are extracted from the reference device's `xbl_a` | A clean checkout cannot build without `Binaries/odin` |
| Mu/Basecore and Silicium submodules are external | The package is not a standalone firmware repository |
| Touch driver performs direct clock/GPIO/PHY programming | Changes require hardware validation |
| Key driver writes restart reason | Boot failure recovery behavior is intentional but visible in PMIC/IMEM state |
| `FtsProtocol.c` contains unused flash routines | Do not expose or call them without a separate review |
| Display vendor driver is optional | Default image relies on firmware GOP plus SimpleFbDxe |
| DSDT is authored from the reference device tree | It is a board description, not a vendor-dumped table |

## Next validation gates

| Gate | Evidence needed |
| --- | --- |
| USB host stability | Repeated connect/disconnect and Windows Device Manager evidence |
| Hardware keys | Power/volume mapping and repeat behavior on odin |
| Cold/warm boot | Repeatable ReadyToBoot and Windows startup |
| Display modes | GOP mode and any vendor DisplayDxe experiment recorded separately |
| Windows ACPI variant | Apply `DSDT-DELTAS.md` to a recompilable DSDT and validate display/touch enumeration |
| Release image | Clean Mu checkout build plus on-device boot log |
