/*
 * odin (Xiaomi Mi MIX 4, SM8350-AC / Snapdragon 888+) Differentiated System Description Table.
 *
 * Authored on 2026-11-06, not dumped. This unit's shipped firmware boots Android from the device
 * tree (androidboot.dtbo_idx=26, dtb_idx=0 in its real bootargs), /sys/firmware/acpi/tables does
 * not exist even under root adb, and a byte search of this unit's xbl_a finds zero occurrences of
 * DSDT, APIC, FACP, GTDT, IORT, MCFG, PPTT or DBG2 - so there is no table here to extract. See
 * ACPI/README.md in this repository for the measurements that rule the dump routes out.
 *
 * Every address below comes from this unit's own applied device tree, captured read-only from the
 * running board into facts/odin-fdt.dts (unit 11b5d7c3, 2106118C, firmware with androidboot.cpuid
 * 0x740e2934), with three exceptions that are SoC-level and named as they are used:
 *   - the eight CPU devices, which the published Silicon/Qualcomm/Lahaina/DSDT_Minimal.asl carries
 *     for this silicon and which this unit's tree confirms as eight qcom,kryo CPUs with
 *     enable-method = "psci";
 *   - the _HID values, which are the silicon's (QCOM24A5, QCOM1A09, QCOM1A16, QCOM1A8B, QCOM1A8C,
 *     QCOM1A36, QCOM1A0C) and match what the pinned Silicium-ACPI submodule declares for SM8350;
 *   - the TLMM window, where the tree declares the node and ACPI declares the pin register block.
 * Nothing is copied from venus or from the MTP reference table, and where those two disagree with
 * this unit's tree this file follows the tree - see the URS0 note.
 *
 * Interrupt numbers are the DT SPI ids plus the 32 GIC SPI offset, which is how the published
 * tables state them: this tree's ufshc interrupts = <0x00 0x109 0x04> becomes 0x00000129, and the
 * MTP table's UFS0 independently carries the same 0x00000129.
 *
 * SPDX-License-Identifier: BSD-2-Clause-Patent
 */
DefinitionBlock ("DSDT.aml", "DSDT", 2, "QCOMM ", "SM8350 ", 0x00000001)
{
    Scope (\_SB)
    {
        /*
         * Eight CPUs: /soc/cpus/cpu0..cpu7, each device_type = "cpu",
         * compatible = "qcom,kryo", enable-method = "psci". 1 Cortex-X1 + 3 Cortex-A78 +
         * 4 Cortex-A55; the clusters and their capacities belong to PPTT, which the submodule
         * already publishes for this silicon.
         */
        Device (CPU0)
        {
            Name (_HID, "ACPI0007")  // _HID: Hardware ID
            Name (_UID, Zero)  // _UID: Unique ID
            Method (_STA, 0, NotSerialized)  // _STA: Status
            {
                Return (0x0F)
            }
        }

        Device (CPU1)
        {
            Name (_HID, "ACPI0007")  // _HID: Hardware ID
            Name (_UID, One)  // _UID: Unique ID
            Method (_STA, 0, NotSerialized)  // _STA: Status
            {
                Return (0x0F)
            }
        }

        Device (CPU2)
        {
            Name (_HID, "ACPI0007")  // _HID: Hardware ID
            Name (_UID, 0x02)  // _UID: Unique ID
            Method (_STA, 0, NotSerialized)  // _STA: Status
            {
                Return (0x0F)
            }
        }

        Device (CPU3)
        {
            Name (_HID, "ACPI0007")  // _HID: Hardware ID
            Name (_UID, 0x03)  // _UID: Unique ID
            Method (_STA, 0, NotSerialized)  // _STA: Status
            {
                Return (0x0F)
            }
        }

        Device (CPU4)
        {
            Name (_HID, "ACPI0007")  // _HID: Hardware ID
            Name (_UID, 0x04)  // _UID: Unique ID
            Method (_STA, 0, NotSerialized)  // _STA: Status
            {
                Return (0x0F)
            }
        }

        Device (CPU5)
        {
            Name (_HID, "ACPI0007")  // _HID: Hardware ID
            Name (_UID, 0x05)  // _UID: Unique ID
            Method (_STA, 0, NotSerialized)  // _STA: Status
            {
                Return (0x0F)
            }
        }

        Device (CPU6)
        {
            Name (_HID, "ACPI0007")  // _HID: Hardware ID
            Name (_UID, 0x06)  // _UID: Unique ID
            Method (_STA, 0, NotSerialized)  // _STA: Status
            {
                Return (0x0F)
            }
        }

        Device (CPU7)
        {
            Name (_HID, "ACPI0007")  // _HID: Hardware ID
            Name (_UID, 0x07)  // _UID: Unique ID
            Method (_STA, 0, NotSerialized)  // _STA: Status
            {
                Return (0x0F)
            }
        }


        /*
         * /soc/ufshc@1d84000: compatible = "qcom,ufshc",
         * reg = <0x1d84000 0x3000 0x1d88000 0x8000 0x1d90000 0x9000>,
         * reg-names = "ufs_mem", "ufs_ice", "ufs_ice_hwkm", interrupts = <0x00 0x109 0x04>.
         * bootargs confirms the boot device: androidboot.bootdevice=1d84000.ufshc,
         * androidboot.ufsid=0x1CE.
         *
         * The three windows are declared separately because the tree separates them. They are
         * contiguous in one span (0x1d84000..0x1d99000), but a merged descriptor would claim
         * 0x1d87000..0x1d88000 and 0x1d90000-0x1d90000 gaps that the node does not describe.
         */
        Device (UFS0)
        {
            Name (_HID, "QCOM24A5")  // _HID: Hardware ID
            Name (_UID, Zero)  // _UID: Unique ID
            Name (_CCA, One)  // _CCA: Cache Coherency Attribute
            Method (_CRS, 0, NotSerialized)  // _CRS: Current Resource Settings
            {
                Name (RBUF, ResourceTemplate ()
                {
                    Memory32Fixed (ReadWrite,
                    0x01D84000,         // Address Base: ufs_mem
                    0x00003000,         // Address Length
                    )
                    Memory32Fixed (ReadWrite,
                    0x01D88000,         // Address Base: ufs_ice
                    0x00008000,         // Address Length
                    )
                    Memory32Fixed (ReadWrite,
                    0x01D90000,         // Address Base: ufs_ice_hwkm
                    0x00009000,         // Address Length
                    )
                    Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive, ,, )
                {
                    0x00000129,
                }
                })

                Return (RBUF)
            }

            Method (_STA, 0, NotSerialized)  // _STA: Status
            {
                Return (0x0F)
            }
        }

        /*
         * /soc/apps-smmu@15000000: compatible = "qcom,qsmmu-v500",
         * reg = <0x15000000 0x100000 0x15182000 0x20>, reg-names = "base", "tcu-base".
         * This is the SMMU that carries the UFS, GPU and peripheral streams the port maps in
         * package/OdinUfsSmmu.c, so both of its windows are declared: the 1 MiB translation block
         * and the 32-byte TCU status register the tree names separately.
         */
        Device (MMU0)
        {
            Name (_HID, "QCOM1A09")  // _HID: Hardware ID
            Name (_UID, Zero)  // _UID: Unique ID
            Name (_CCA, One)  // _CCA: Cache Coherency Attribute
            Method (_CRS, 0, NotSerialized)  // _CRS: Current Resource Settings
            {
                Name (RBUF, ResourceTemplate ()
                {
                    Memory32Fixed (ReadWrite,
                    0x15000000,         // Address Base: base
                    0x00100000,         // Address Length
                    )
                    Memory32Fixed (ReadWrite,
                    0x15182000,         // Address Base: tcu-base
                    0x00000020,         // Address Length
                    )
                })

                Return (RBUF)
            }

            Method (_STA, 0, NotSerialized)  // _STA: Status
            {
                Return (0x0F)
            }
        }

        /*
         * /soc/qcom,kgsl-iommu@3da0000: compatible = "qcom,kgsl-smmu-v2",
         * reg = <0x3da0000 0x20000>. The GPU's own SMMU, separate from the apps SMMU, and the
         * second instance of the silicon's QCOM1A09 id.
         */
        Device (MMU1)
        {
            Name (_HID, "QCOM1A09")  // _HID: Hardware ID
            Name (_UID, One)  // _UID: Unique ID
            Name (_CCA, One)  // _CCA: Cache Coherency Attribute
            Method (_CRS, 0, NotSerialized)  // _CRS: Current Resource Settings
            {
                Name (RBUF, ResourceTemplate ()
                {
                    Memory32Fixed (ReadWrite,
                    0x03DA0000,         // Address Base
                    0x00020000,         // Address Length
                    )
                })

                Return (RBUF)
            }

            Method (_STA, 0, NotSerialized)  // _STA: Status
            {
                Return (0x0F)
            }
        }

        /*
         * /soc/qcom,qup_uart@98c000: compatible = "qcom,msm-geni-console",
         * reg = <0x98c000 0x4000>, interrupts = <0x00 0x25c 0x04>. This is the console the running
         * board actually uses: /chosen/serial0 = "/soc/qcom,qup_uart@98c000" and
         * bootargs console=ttyMSM0,115200n8.
         */
        Device (UARD)
        {
            Name (_HID, "QCOM1A16")  // _HID: Hardware ID
            Name (_UID, 0x03)  // _UID: Unique ID: serial engine 3 of the first wrapper
            Name (_CCA, Zero)  // _CCA: Cache Coherency Attribute
            Method (_CRS, 0, NotSerialized)  // _CRS: Current Resource Settings
            {
                Name (RBUF, ResourceTemplate ()
                {
                    Memory32Fixed (ReadWrite,
                    0x0098C000,         // Address Base
                    0x00004000,         // Address Length
                    )
                    Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive, ,, )
                {
                    0x0000027C,
                }
                })

                Return (RBUF)
            }

            Method (_STA, 0, NotSerialized)  // _STA: Status
            {
                Return (0x0F)
            }
        }

        /*
         * /soc/qcom,qupv3_0_geni_se@9c0000: compatible = "qcom,qupv3-geni-se",
         * reg = <0x9c0000 0x2000>. Its serial engines are the 0x980000..0x99ffff block, which is
         * where this tree puts the console above (0x98c000) and spi@988000, the one SPI engine
         * with status = "ok" in this wrapper.
         *
         * The published SM8350 tables declare this wrapper at 0x0A600000 with a 1 MiB length. That
         * is not this unit's tree: 0xa600000 is the DWC3 controller, which the same bootargs names
         * as androidboot.usbcontroller=a600000.dwc3. Following the tree, only the wrapper's own
         * registers are declared here, and the engines it arbitrates are declared where they are
         * actually used - the console above, at 0x98c000 inside this wrapper's engine range.
         */
        Device (URS0)
        {
            Name (_HID, "QCOM1A8B")  // _HID: Hardware ID
            Name (_UID, Zero)  // _UID: Unique ID
            Name (_CCA, Zero)  // _CCA: Cache Coherency Attribute
            Method (_CRS, 0, NotSerialized)  // _CRS: Current Resource Settings
            {
                Name (RBUF, ResourceTemplate ()
                {
                    Memory32Fixed (ReadWrite,
                    0x009C0000,         // Address Base: qcom,qupv3_0_geni_se@9c0000
                    0x00002000,         // Address Length
                    )
                })

                Return (RBUF)
            }

            Method (_STA, 0, NotSerialized)  // _STA: Status
            {
                Return (0x0F)
            }
        }

        /*
         * /soc/qcom,qupv3_1_geni_se@ac0000: compatible = "qcom,qupv3-geni-se",
         * reg = <0xac0000 0x2000>, engines at 0xa80000..0xa9ffff.
         *
         * This is the wrapper the touch panel hangs off: /soc/spi@a8c000 is
         * compatible = "qcom,spi-geni", reg = <0xa8c000 0x4000>, interrupts = <0x00 0x164 0x04>
         * and status = "ok", and it is the engine the FocalTech controller is probed on
         * (the recovery kernel registered its input device under a8c000.spi). The dmesg line,
         * the DT node and the ACPI window agree on the same address, which is why the engine's own
         * window is declared inside this device: on this board the wrapper exists to reach it.
         */
        Device (URS1)
        {
            Name (_HID, "QCOM1A8C")  // _HID: Hardware ID
            Name (_CID, Package (0x02)  // _CID: Compatible ID
            {
                "PNP0CA1",
                "QCOMFFE1"
            })
            Name (_UID, One)  // _UID: Unique ID
            Name (_CCA, Zero)  // _CCA: Cache Coherency Attribute
            Method (_CRS, 0, NotSerialized)  // _CRS: Current Resource Settings
            {
                Name (RBUF, ResourceTemplate ()
                {
                    Memory32Fixed (ReadWrite,
                    0x00AC0000,         // Address Base: qcom,qupv3_1_geni_se@ac0000
                    0x00002000,         // Address Length
                    )
                    Memory32Fixed (ReadWrite,
                    0x00A8C000,         // Address Base: spi@a8c000, the touch engine
                    0x00004000,         // Address Length
                    )
                    Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive, ,, )
                {
                    0x00000184,
                }
                })

                Return (RBUF)
            }

            Method (_STA, 0, NotSerialized)  // _STA: Status
            {
                Return (0x0F)
            }
        }

        /*
         * /soc/msm_gpu: qcom,kgsl-3d0@3d00000: compatible = "qcom,kgsl-3d0", status = "ok",
         * interrupts = <0x00 0x12c 0x04>,
         * reg = <0x3d00000 0x40000 0x3d61000 0x800 0x3de0000 0x10000 0x3d8b000 0x2000
         *        0x6900000 0x80000 0x634000 0x1000 0x636000 0x1000>,
         * reg-names = "kgsl_3d0_reg_memory", "cx_dbgc", "rscc", "isense_cntl", "qdss_gfx",
         *             "rdpm_cx", "rdpm_mx".
         *
         * All seven windows are the graphics node's own and are declared in the tree's order, so
         * each name above pairs with one descriptor below. The first is the register block this
         * port addresses as OGP_GPU_BASE.
         *
         * What is deliberately NOT here: the GPU clock controller. On this unit it is its own node,
         * /soc/clock_gpucc: qcom,gpucc@3d90000, compatible = "qcom,lahaina-gpucc", "syscon",
         * reg = <0x3d90000 0x9000>, which lies between the node's isense_cntl window (ending
         * 0x3d8d000) and its rscc window (starting 0x3de0000) rather than inside either. The
         * published SM8350 tables fold it into a ten-window monitor device with no _HID of its
         * own. This board has no ACPI driver for a clock controller, and nothing in the kernel
         * maps GPUCC yet either: the power board names it as its own window (OGP_W_GPUCC in
         * package/OdinGpuPowerBoard.h, based at 0x3d90000) and waits for a caller that has mapped
         * it. So declaring it under some other device's id would invent a binding nothing
         * implements.
         */
        Device (GPU0)
        {
            Name (_HID, "QCOM1A36")  // _HID: Hardware ID
            Name (_UID, Zero)  // _UID: Unique ID
            Name (_CCA, One)  // _CCA: Cache Coherency Attribute
            Method (_CRS, 0, NotSerialized)  // _CRS: Current Resource Settings
            {
                Name (RBUF, ResourceTemplate ()
                {
                    Memory32Fixed (ReadWrite,
                    0x03D00000,         // Address Base: kgsl_3d0_reg_memory
                    0x00040000,         // Address Length
                    )
                    Memory32Fixed (ReadWrite,
                    0x03D61000,         // Address Base: cx_dbgc
                    0x00000800,         // Address Length
                    )
                    Memory32Fixed (ReadWrite,
                    0x03DE0000,         // Address Base: rscc
                    0x00010000,         // Address Length
                    )
                    Memory32Fixed (ReadWrite,
                    0x03D8B000,         // Address Base: isense_cntl
                    0x00002000,         // Address Length
                    )
                    Memory32Fixed (ReadWrite,
                    0x06900000,         // Address Base: qdss_gfx
                    0x00080000,         // Address Length
                    )
                    Memory32Fixed (ReadWrite,
                    0x00634000,         // Address Base: rdpm_cx
                    0x00001000,         // Address Length
                    )
                    Memory32Fixed (ReadWrite,
                    0x00636000,         // Address Base: rdpm_mx
                    0x00001000,         // Address Length
                    )
                    Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive, ,, )
                {
                    0x0000014C,
                }
                })

                Return (RBUF)
            }

            Method (_STA, 0, NotSerialized)  // _STA: Status
            {
                Return (0x0F)
            }
        }

        /*
         * /soc/pinctrl@f000000: compatible = "qcom,lahaina-pinctrl", reg = <0xf000000 0x1000000>,
         * interrupts = <0x00 0xd0 0x04>, gpio-controller and interrupt-controller.
         *
         * This is where the open question the port carried from the register survey settles. The
         * node starts at 0xf000000 and spans 16 MiB; the per-pin control registers begin 1 MiB
         * inside it, which is the vendor driver's REG_BASE offset, and both published SM8350
         * tables declare the GPIO device at exactly 0x0F100000 for exactly 3 MiB. So the node base
         * and the ACPI base are two views of one block rather than a contradiction: the pin for
         * TLMM offset N sits at 0x0F100000 + N * 0x1000, and tb_tlmm_ctl() stays offset-based so
         * that whichever base a caller holds, the arithmetic shape is the one pinned by
         * package/OdinBoardTests.c. The 3 MiB length covers 768 pins, and this tree's pinctrl
         * nodes reach as far as GPIO 183 (the display TE and reset lines the panel keeps).
         */
        Device (GIO0)
        {
            Name (_HID, "QCOM1A0C")  // _HID: Hardware ID
            Name (_UID, Zero)  // _UID: Unique ID
            Name (_CCA, Zero)  // _CCA: Cache Coherency Attribute
            Method (_CRS, 0, NotSerialized)  // _CRS: Current Resource Settings
            {
                Name (RBUF, ResourceTemplate ()
                {
                    Memory32Fixed (ReadWrite,
                    0x0F100000,         // Address Base: pin control block (node 0xf000000 + 0x100000)
                    0x00300000,         // Address Length
                    )
                    Interrupt (ResourceConsumer, Level, ActiveHigh, Exclusive, ,, )
                {
                    0x000000F0,
                }
                })

                Return (RBUF)
            }

            Method (_STA, 0, NotSerialized)  // _STA: Status
            {
                Return (0x0F)
            }
        }
    }
}
