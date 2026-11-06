  INF MdeModulePkg/Core/Dxe/DxeMain.inf
  INF MdeModulePkg/Universal/PCD/Dxe/Pcd.inf

  INF Binaries/odin/QcomPkg/Drivers/EnvDxe/EnvDxe.inf

  INF MdeModulePkg/Universal/ReportStatusCodeRouter/RuntimeDxe/ReportStatusCodeRouterRuntimeDxe.inf
  INF MdeModulePkg/Universal/StatusCodeHandler/RuntimeDxe/StatusCodeHandlerRuntimeDxe.inf
  INF ArmPkg/Drivers/CpuDxe/CpuDxe.inf
  INF MdeModulePkg/Core/RuntimeDxe/RuntimeDxe.inf
  INF MdeModulePkg/Universal/SecurityStubDxe/SecurityStubDxe.inf

  INF Binaries/odin/QcomPkg/Drivers/ShmBridgeDxe/ShmBridgeDxeLA.inf
  INF Binaries/odin/QcomPkg/Drivers/TzDxe/ScmDxeLA.inf
  INF Binaries/odin/QcomPkg/Drivers/TzDxe/TzDxeLA.inf
  # Disarms the TZ hard-hang watchdog; dispatch order is set by Include/APRIORI.inc (see there).
  INF Binaries/odin/QcomPkg/Drivers/QcomWDogDxe/QcomWDogDxe.inf

  INF MdeModulePkg/Universal/WatchdogTimerDxe/WatchdogTimer.inf
  INF MdeModulePkg/Universal/CapsuleRuntimeDxe/CapsuleRuntimeDxe.inf
  INF MdeModulePkg/Universal/Variable/RuntimeDxe/VariableRuntimeDxe.inf
  INF EmbeddedPkg/EmbeddedMonotonicCounter/EmbeddedMonotonicCounter.inf
  INF MdeModulePkg/Universal/ResetSystemRuntimeDxe/ResetSystemRuntimeDxe.inf
  INF EmbeddedPkg/RealTimeClockRuntimeDxe/RealTimeClockRuntimeDxe.inf
  INF EmbeddedPkg/MetronomeDxe/MetronomeDxe.inf
  INF MdeModulePkg/Universal/HiiDatabaseDxe/HiiDatabaseDxe.inf
  INF ArmPkg/Drivers/ArmGicDxe/ArmGicDxe.inf
  INF ArmPkg/Drivers/TimerDxe/TimerDxe.inf

  INF Binaries/odin/QcomPkg/Drivers/ChipInfoDxe/ChipInfoDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/PlatformInfoDxe/PlatformInfoDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/ProjectInfoDxe/ProjectInfoDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/DALSYSDxe/DALSYSDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/HALIOMMUDxe/HALIOMMUDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/HWIODxe/HWIODxe.inf

  INF MdeModulePkg/Universal/DevicePathDxe/DevicePathDxe.inf

  # The two halves of the kernel handoff, in the volume in front of the disk stack they hand over to:
  # UniXNURamDiskDxe publishes the boot image's ramdisk as a block device, and DarwinBoot loads the
  # Mach-O it finds on the FAT volume that sits on it. A driver read off a volume is refused by this
  # build's image verification, so both have to be compiled in. Placement copied from sheng's
  # Include/DXE.inc. An entry in Include/APRIORI.inc alone does not put a module in the volume - the
  # APRIORI block only orders the dispatch of files the FV already lists.
  INF UniXNUPkg/Driver/UniXNURamDiskDxe/UniXNURamDiskDxe.inf
  INF DarwinBootPkg/Driver/DarwinBoot.inf

  INF MdeModulePkg/Universal/Disk/DiskIoDxe/DiskIoDxe.inf
  INF MdeModulePkg/Universal/Disk/PartitionDxe/PartitionDxe.inf
  INF FatPkg/EnhancedFatDxe/Fat.inf
  INF MdeModulePkg/Universal/Disk/UnicodeCollation/EnglishDxe/EnglishDxe.inf

  # odin's bring-up trace, in the volume and dispatched by Include/APRIORI.inc right after TimerDxe -
  # see the comment there for why it moved off the storage stack. Its file sink still needs the disk
  # drivers above, so it stays listed beside them; APRIORI alone decides when it runs.
  INF odinPkg/Drivers/OdinBringupLog/OdinBringupLog.inf

  INF Binaries/odin/QcomPkg/Drivers/UFSDxe/UFSDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/CmdDbDxe/CmdDbDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/PwrUtilsDxe/PwrUtilsDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/RpmhDxe/RpmhDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/NpaDxe/NpaDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/ULogDxe/ULogDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/VcsDxe/VcsDxe.inf
  # Out for the ClockDxe bisect; see the measured reason in Include/APRIORI.inc, where this entry
  # also stops being dispatched. An APRIORI entry only orders a file the volume contains, so both
  # lines have to go together or the driver is simply dispatched later by its dependencies instead.
  # INF Binaries/odin/QcomPkg/Drivers/ClockDxe/ClockDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/ICBDxe/ICBDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/SmemDxe/SmemDxe.inf
  INF MdeModulePkg/Universal/BdsDxe/BdsDxe.inf
  INF EmbeddedPkg/SimpleTextInOutSerial/SimpleTextInOutSerial.inf
  INF MdeModulePkg/Universal/PrintDxe/PrintDxe.inf
  INF MdeModulePkg/Universal/Console/ConPlatformDxe/ConPlatformDxe.inf
  INF MdeModulePkg/Universal/Console/ConSplitterDxe/ConSplitterDxe.inf
  INF MdeModulePkg/Universal/Console/GraphicsConsoleDxe/GraphicsConsoleDxe.inf

!if $(USE_CUSTOM_DISPLAY_DRIVER) == 1
  INF Binaries/odin/QcomPkg/Drivers/CPRDxe/CPRDxe.inf
!endif
  INF Binaries/odin/QcomPkg/Drivers/GpiDxe/GpiDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/I2CDxe/I2CDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/SPIDxe/SPIDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/SPMIDxe/SPMIDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/PmicDxe/PmicDxeLa.inf
  INF Binaries/odin/QcomPkg/Drivers/SdccDxe/SdccDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/TLMMDxe/TLMMDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/FeatureEnablerDxe/FeatureEnablerDxe.inf

!if $(USE_CUSTOM_DISPLAY_DRIVER) == 1
  INF Binaries/odin/QcomPkg/Drivers/DisplayDxe/DisplayDxe.inf
!else
  INF SiliciumPkg/Drivers/SimpleFbDxe/SimpleFbDxe.inf
!endif

  INF Binaries/odin/QcomPkg/Drivers/ButtonsDxe/ButtonsDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/ChargerExDxe/ChargerExDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/IPCCDxe/IPCCDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/GLinkDxe/GLinkDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/PmicGlinkDxe/PmicGlinkDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/QcomChargerDxe/QcomChargerDxeLA.inf
  INF Binaries/odin/QcomPkg/Drivers/UsbPwrCtrlDxe/UsbPwrCtrlDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/TsensDxe/TsensDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/DDRInfoDxe/DDRInfoDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/UsbfnDwc3Dxe/UsbfnDwc3Dxe.inf
  INF Binaries/odin/QcomPkg/Drivers/XhciPciEmulationDxe/XhciPciEmulationDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/XhciDxe/XhciDxe.inf

  INF MdeModulePkg/Bus/Usb/UsbBusDxe/UsbBusDxe.inf
  INF MdeModulePkg/Bus/Usb/UsbKbDxe/UsbKbDxe.inf
  INF MdeModulePkg/Bus/Usb/UsbMassStorageDxe/UsbMassStorageDxe.inf

  INF Binaries/odin/QcomPkg/Drivers/UsbMsdDxe/UsbMsdDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/UsbDeviceDxe/UsbDeviceDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/UsbConfigDxe/UsbConfigDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/UsbInitDxe/UsbInitDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/UCDxe/UCDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/RNGDxe/RngDxe.inf
  #INF Binaries/odin/QcomPkg/Drivers/PILDxe/PILDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/PILProxyDxe/PILProxyDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/SPSSDxe/SPSSDxe.inf

