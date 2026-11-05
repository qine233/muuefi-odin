APRIORI DXE {
  INF MdeModulePkg/Core/Dxe/DxeMain.inf
  INF MdeModulePkg/Universal/PCD/Dxe/Pcd.inf

  INF Binaries/odin/QcomPkg/Drivers/EnvDxe/EnvDxe.inf

  INF MdeModulePkg/Universal/ReportStatusCodeRouter/RuntimeDxe/ReportStatusCodeRouterRuntimeDxe.inf
  INF MdeModulePkg/Universal/StatusCodeHandler/RuntimeDxe/StatusCodeHandlerRuntimeDxe.inf
  INF MdeModulePkg/Core/RuntimeDxe/RuntimeDxe.inf
  INF ArmPkg/Drivers/CpuDxe/CpuDxe.inf
  INF ArmPkg/Drivers/ArmGicDxe/ArmGicDxe.inf
  INF EmbeddedPkg/MetronomeDxe/MetronomeDxe.inf
  INF ArmPkg/Drivers/TimerDxe/TimerDxe.inf

  INF Binaries/odin/QcomPkg/Drivers/SmemDxe/SmemDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/DALSYSDxe/DALSYSDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/HWIODxe/HWIODxe.inf
  INF Binaries/odin/QcomPkg/Drivers/ChipInfoDxe/ChipInfoDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/PlatformInfoDxe/PlatformInfoDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/ProjectInfoDxe/ProjectInfoDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/HALIOMMUDxe/HALIOMMUDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/ULogDxe/ULogDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/CmdDbDxe/CmdDbDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/PwrUtilsDxe/PwrUtilsDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/NpaDxe/NpaDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/RpmhDxe/RpmhDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/VcsDxe/VcsDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/ClockDxe/ClockDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/ICBDxe/ICBDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/ShmBridgeDxe/ShmBridgeDxeLA.inf
  INF Binaries/odin/QcomPkg/Drivers/TzDxe/ScmDxeLA.inf
  INF Binaries/odin/QcomPkg/Drivers/TLMMDxe/TLMMDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/I2CDxe/I2CDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/SPMIDxe/SPMIDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/PmicDxe/PmicDxeLa.inf

  # The payload is the boot image's ramdisk, and this build's image verification refuses a driver
  # read off a volume, so both halves of the kernel handoff have to be compiled in ahead of the disk
  # stack: UniXNURamDiskDxe publishes the FDT initrd as Block Io, and DarwinBoot then reads the FAT
  # filesystem it becomes and loads the Mach-O kernel. The files themselves are listed in DXE.inc -
  # an APRIORI entry only orders the dispatch of a file the volume already contains.
  INF UniXNUPkg/Driver/UniXNURamDiskDxe/UniXNURamDiskDxe.inf
  INF DarwinBootPkg/Driver/DarwinBoot.inf

  INF MdeModulePkg/Universal/Disk/DiskIoDxe/DiskIoDxe.inf
  INF MdeModulePkg/Universal/Disk/PartitionDxe/PartitionDxe.inf
  INF MdeModulePkg/Universal/Disk/UnicodeCollation/EnglishDxe/EnglishDxe.inf

  INF Binaries/odin/QcomPkg/Drivers/SdccDxe/SdccDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/UFSDxe/UFSDxe.inf

  INF FatPkg/EnhancedFatDxe/Fat.inf

  # odin's own bring-up trace, dispatched at the earliest point where its sink can exist: the log it
  # writes is a file, and the four drivers that make that file possible - DiskIo, Partition, UFSDxe
  # and Fat - are the APRIORI entries immediately above. Everything the firmware does after here is
  # recorded, and the absence of the file localises a stop to the storage stack itself. The file
  # itself is listed in DXE.inc, next to the drivers it follows.
  # See Drivers/OdinBringupLog/OdinBringupLog.c for what each line of the trace means.
  INF odinPkg/Drivers/OdinBringupLog/OdinBringupLog.inf

  INF Binaries/odin/QcomPkg/Drivers/TzDxe/TzDxeLA.inf

  INF MdeModulePkg/Universal/Variable/RuntimeDxe/VariableRuntimeDxe.inf

  INF Binaries/odin/QcomPkg/Drivers/DDRInfoDxe/DDRInfoDxe.inf

  INF MdeModulePkg/Universal/ResetSystemRuntimeDxe/ResetSystemRuntimeDxe.inf

  INF Binaries/odin/QcomPkg/Drivers/FeatureEnablerDxe/FeatureEnablerDxe.inf

!if $(USE_CUSTOM_DISPLAY_DRIVER) == 1
  INF Binaries/odin/QcomPkg/Drivers/DisplayDxe/DisplayDxe.inf
!else
  INF SiliciumPkg/Drivers/SimpleFbDxe/SimpleFbDxe.inf
!endif

  INF Binaries/odin/QcomPkg/Drivers/PILProxyDxe/PILProxyDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/PILDxe/PILDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/SPSSDxe/SPSSDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/IPCCDxe/IPCCDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/GLinkDxe/GLinkDxe.inf

  INF MdeModulePkg/Universal/WatchdogTimerDxe/WatchdogTimer.inf
  INF MdeModulePkg/Universal/SecurityStubDxe/SecurityStubDxe.inf
  INF EmbeddedPkg/EmbeddedMonotonicCounter/EmbeddedMonotonicCounter.inf
  INF EmbeddedPkg/RealTimeClockRuntimeDxe/RealTimeClockRuntimeDxe.inf
  INF MdeModulePkg/Universal/PrintDxe/PrintDxe.inf
  INF MdeModulePkg/Universal/DevicePathDxe/DevicePathDxe.inf
  INF MdeModulePkg/Universal/CapsuleRuntimeDxe/CapsuleRuntimeDxe.inf
  INF MdeModulePkg/Universal/HiiDatabaseDxe/HiiDatabaseDxe.inf
  INF MdeModulePkg/Universal/BdsDxe/BdsDxe.inf

  INF Binaries/odin/QcomPkg/Drivers/SPIDxe/SPIDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/PmicGlinkDxe/PmicGlinkDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/UsbPwrCtrlDxe/UsbPwrCtrlDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/QcomChargerDxe/QcomChargerDxeLA.inf
  INF Binaries/odin/QcomPkg/Drivers/ChargerExDxe/ChargerExDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/UsbfnDwc3Dxe/UsbfnDwc3Dxe.inf
  INF Binaries/odin/QcomPkg/Drivers/XhciPciEmulationDxe/XhciPciEmulationDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/XhciDxe/XhciDxe.inf

  INF MdeModulePkg/Bus/Usb/UsbBusDxe/UsbBusDxe.inf
  INF MdeModulePkg/Bus/Usb/UsbKbDxe/UsbKbDxe.inf
  INF MdeModulePkg/Bus/Usb/UsbMassStorageDxe/UsbMassStorageDxe.inf

  INF Binaries/odin/QcomPkg/Drivers/UsbMsdDxe/UsbMsdDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/UsbDeviceDxe/UsbDeviceDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/UsbConfigDxe/UsbConfigDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/ButtonsDxe/ButtonsDxe.inf
!if $(USE_CUSTOM_DISPLAY_DRIVER) == 1
  INF Binaries/odin/QcomPkg/Drivers/CPRDxe/CPRDxe.inf
!endif
  INF Binaries/odin/QcomPkg/Drivers/GpiDxe/GpiDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/UCDxe/UCDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/RNGDxe/RngDxe.inf

  INF EmbeddedPkg/SimpleTextInOutSerial/SimpleTextInOutSerial.inf
  INF MdeModulePkg/Universal/Console/ConPlatformDxe/ConPlatformDxe.inf
  INF MdeModulePkg/Universal/Console/ConSplitterDxe/ConSplitterDxe.inf
  INF MdeModulePkg/Universal/Console/GraphicsConsoleDxe/GraphicsConsoleDxe.inf
}
