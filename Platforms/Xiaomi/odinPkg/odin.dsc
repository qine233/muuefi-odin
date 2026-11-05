##
#  odinPkg - Xiaomi Mi MIX 4 (odin, SM8350-AC / Snapdragon 888 Plus)
#  Derived from the venus port (SM8350, Mi 11): same SoC family, so the shared
#  LahainaPkg include, the register map and the PEI layout carry over. Board-specific
#  values below cite their source; see PORTING-odin.md for the delta against venus.
#
#  SPDX-License-Identifier: BSD-2-Clause-Patent
##

################################################################################
#
# Defines Section - statements that will be processed to create a Makefile.
#
################################################################################
[Defines]
  PLATFORM_NAME                  = odin
  PLATFORM_GUID                  = 186335EA-CEB0-4FBC-9604-FE6EDFC62C67
  PLATFORM_VERSION               = 0.1
  DSC_SPECIFICATION              = 0x00010005
  OUTPUT_DIRECTORY               = Build/odinPkg
  SUPPORTED_ARCHITECTURES        = AARCH64
  BUILD_TARGETS                  = RELEASE|DEBUG
  SKUID_IDENTIFIER               = DEFAULT
  FLASH_DEFINITION               = odinPkg/odin.fdf

  # The vendor DisplayDxe and this board's Panel_K8 description are both extracted now, but the
  # shared driver stays selected because that is what venus.dsc ships and what the first boot is
  # planned against: firmware GOP, then SimpleFbDxe. Flip to 1 to exercise the vendor driver.
  USE_CUSTOM_DISPLAY_DRIVER      = 0

  #
  # 0 = SM8350
  # 1 = SM8350-AB
  # 2 = SM8350-AC   <- Mi MIX 4 uses the Plus clocked variant (prime core 2.995 GHz)
  #
  SOC_TYPE                       = 2

!include LahainaPkg/LahainaPkg.dsc.inc

[PcdsFixedAtBuild]
  #
  # DDR Memory. Matches the vendor reservation map: hyp_mem starts at 0x80000000
  # (lahaina.dtsi:298-300), so DRAM is based there.
  #
  gArmTokenSpaceGuid.PcdSystemMemoryBase|0x80000000

  #
  # UEFI Stack. Kept at the venus value, which the shared LahainaPkg PEI expects;
  # see Library/MemoryMapLib/MemoryMapLib.c for the whole window.
  #
  gArmPlatformTokenSpaceGuid.PcdCPUCoresStackBase|0x9FF90000
  gArmPlatformTokenSpaceGuid.PcdCPUCorePrimaryStackSize|0x40000

  #
  # SMBIOS. Retail model number needs confirmation from the device (ro.product.model).
  #
  gSiliciumPkgTokenSpaceGuid.PcdSmbiosSystemManufacturer|"Xiaomi"
  gSiliciumPkgTokenSpaceGuid.PcdSmbiosSystemModel|"Mi MIX 4"
  gSiliciumPkgTokenSpaceGuid.PcdSmbiosSystemRetailModel|"odin"
  # Measured on the unit this port was prepared against: ro.product.model is 2106118C.
  gSiliciumPkgTokenSpaceGuid.PcdSmbiosSystemRetailSku|"2106118C"
  gSiliciumPkgTokenSpaceGuid.PcdSmbiosSystemBoardModel|"odin"

  #
  # Simple Frame Buffer.
  # 1080x2400 is quoted from the board panel description, not from the datasheet:
  # display/dsi-panel-k8-42-02-0a-dsc-cmd.dtsi lines 52-53 (width 1080, height 2400).
  # The vendor panel is portrait-native; if the scanout hands over rotated, set the
  # geometry from the observed GOP mode instead of swapping these two values here.
  #
  gSiliciumPkgTokenSpaceGuid.PcdFrameBufferWidth|1080
  gSiliciumPkgTokenSpaceGuid.PcdFrameBufferHeight|2400
  gSiliciumPkgTokenSpaceGuid.PcdFrameBufferColorDepth|32

  #
  # Platform PEI: lahaina.
  #
  gQcomPkgTokenSpaceGuid.PcdPlatformType|"LA"

[LibraryClasses]
  #
  # Memory Libraries
  #
  MemoryMapLib|odinPkg/Library/MemoryMapLib/MemoryMapLib.inf

  #
  # QCOM Libraries
  #
  ConfigurationMapLib|odinPkg/Library/ConfigurationMapLib/ConfigurationMapLib.inf

[Components]
  #
  # ACPI Tables
  #
  odin/AcpiTables.inf

  #
  # UniXNU integration, module for module as docs/porting/uefi-firmware ("Required integration")
  # lists it, in the placement sheng's board DSC uses: the boot-menu application, the boot-option
  # registrar, the driver that turns the FDT initrd into a block device, and the XNU loader itself.
  # Without these four the firmware volume can hand over control but has nothing to hand a kernel
  # to - there is no Mach-O reader and no way to see the payload ramdisk.
  #
  UniXNUPkg/Application/UniXNU/UniXNU.inf
  UniXNUPkg/Driver/UniXNUDxe/UniXNUDxe.inf
  UniXNUPkg/Driver/UniXNURamDiskDxe/UniXNURamDiskDxe.inf
  DarwinBootPkg/Driver/DarwinBoot.inf

  #
  # Bring-up trace (see Drivers/OdinBringupLog/OdinBringupLog.c for what it writes and why).
  #
  odinPkg/Drivers/OdinBringupLog/OdinBringupLog.inf

[LibraryClasses]
  #
  # Shared by the application and the registrar; HobLib and FdtLib already come from
  # SiliciumPkg.dsc.inc, which is the same chain sheng builds on.
  #
  UniXNULib|UniXNUPkg/Library/UniXNULib/UniXNULib.inf
