# odin Windows DSDT board deltas

First-pass `DSDT.aml` is `DSDT_8350_MTP.aml` (WOA-Project/acpi_oem_qcom_common, 8350/builtin)
unmodified. Before Windows enumerates display and touch on odin, apply these deltas. Addresses
are odin's own applied device tree (`UniXNU-odin/facts/odin-fdt.dts`, unit 11b5d7c3); the
MTP values come from the published SM8350 reference table.

| Device / scope | MTP value | odin value | Source |
| --- | --- | --- | --- |
| `URS0` (QCOM1A8B, QUPv3 wrapper 0) | `0x0A600000` 1 MiB | `0x009C0000` 8 KiB | odin DSDT.asl URS0 note; 0xa600000 is the DWC3 USB controller, not the wrapper |
| `GPU0` (QCOM1A36) | 10-window monitor folding in GPUCC | 7 windows, no GPUCC device | odin DSDT.asl GPU0 note; GPUCC is its own node at 0x3d90000 |
| Panel (MIPI DSI) | MTP/QRD panel | K8 42 02 0a DSC cmd, 1080x2400 | `dsi-panel-k8-42-02-0a-dsc-cmd.dtsi` (from odin.dsc) |
| Display reserved region | MTP default | `0xEA600000` / `0x2300000` | `lahaina.dtsi:484-487`, odin.dsc |
| Touch (SPI engine 1) | MTP touch | FocalTech FTM5 on `spi@a8c000` (0xa8c000, IRQ 0x184) | odin DSDT.asl URS1 |
| UFS geometry | same as odin (0x1d84000 / 0x1d88000 / 0x1d90000, IRQ 0x129) | unchanged | odin DSDT.asl UFS0; MTP independently matches |
| SMBIOS strings | `MTP08350` | `Mi MIX 4` / `odin` / `2106118C` | odin.dsc SMBIOS PCDs |
| TLMM (GIO0, QCOM1A0C) | 0x0F100000 3 MiB | unchanged | odin DSDT.asl GIO0; both agree |

SoC-level tables (IORT/MCFG/PPTT/CSRT/DBG2/SPCR/FACS/APIC/FACP/GTDT) are board-agnostic and
are used as-is.

## Why the decompiled .dsl is not the working source yet

The `.dsl` sources (`8350/src/DSDT_8350_MTP.dsl`, and the venus `Decompiled/DSDT.dsl`) are
disassembler output and do not recompile under iasl: same-table forward references
(`\_SB.GLNK`, `\_SB.IPC0`, `\_SB.ARPC`, `\_SB.PCI1`, ...) and a brace misplacement around
`PCI1` yield `Object does not exist` / `Object is not accessible from this scope`. The fix is
to add `External (...) DeviceObj` forward declarations and repair the `PCI1` scope before the
deltas above can be edited in source; until then the compiled `.aml` is the base.
