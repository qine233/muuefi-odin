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

  # odin's own bring-up trace, moved from behind the storage stack to right after the timer on
  # 2026-11-07. Its file and variable sinks both need a rooted recovery to read back, and the two
  # device runs so far had neither, so the panel - reached through DEBUG, which this build routes to
  # the framebuffer serial port - is the only instrument that shows a reset point live. Placed after
  # TimerDxe so the 1 s heartbeat can be armed at entry; before that, gBS->SetTimer has no timer arch
  # protocol to call and the ticks would never start. The file sink degrades gracefully: the entry
  # flush finds no volume, and each later tick retries FindLogVolume, so the file still appears once
  # the storage stack has run. See Drivers/OdinBringupLog/OdinBringupLog.c for what each line means.
  INF odinPkg/Drivers/OdinBringupLog/OdinBringupLog.inf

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

  # Bring-up bisect, 2026-11-07. This entry is the 24th in the list and the panel stops on it: on two
  # consecutive `fastboot boot` runs of the same image, ClockDxe is the last "Loading driver at ..."
  # line printed and ICBDxe - the next entry - is never loaded at all, so its entry point does not
  # return. Neither run left a trace variable or a BootOrder entry, so nothing downstream ever ran.
  # The clock blob is odin's own (sliced from facts/xbl_a.img), the APRIORI order is byte-comparable
  # with the working venus board's, and the memory map has since been aligned with this unit's
  # uefiplat.cfg without changing the outcome, so the remaining variable is the driver itself.
  # Dropping it here and in DXE.inc asks one question: does the dispatch reach BDS and DarwinBoot
  # without it? GCC clocks are already configured by XBL, and the payload is read from the initrd
  # rather than from UFS, so nothing this boot needs is expected to depend on the driver. Restoring
  # it is one line, and if UFS or the panel turns out to need its protocol, this comment is the
  # record of why it was out.
  # INF Binaries/odin/QcomPkg/Drivers/ClockDxe/ClockDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/ICBDxe/ICBDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/ShmBridgeDxe/ShmBridgeDxeLA.inf
  INF Binaries/odin/QcomPkg/Drivers/TzDxe/ScmDxeLA.inf
  INF Binaries/odin/QcomPkg/Drivers/TLMMDxe/TLMMDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/I2CDxe/I2CDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/SPMIDxe/SPMIDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/PmicDxe/PmicDxeLa.inf

  # The hardware hard-hang watchdog, disarmed through a TZ SCM call. 2026-11-07: after the memory-map
  # fix the panel's last "Loading driver" line before the reset became TzDxeLA, a few seconds later,
  # with no exception dump and no OdinBringupLog tick lines in between - a watchdog bark, not a data
  # abort and not the 40 s budget reset. The vendor's APRIORI lists QcomWDogDxe
  # (040E1E61-0AFB-411B-9EC9-00F3FC59CC13) two entries after TzDxeLA and this build had dropped it
  # entirely, so nothing ever disarmed the TZ watchdog and it barked right where the vendor would have
  # stopped it. Its depex is empty (TRUE), so it can dispatch here, in front of TzDxeLA, where it must
  # run to disarm the watchdog before TzDxeLA's slow secure-image load trips it. The Enabled/Disabled
  # setting is an EFI variable that does not exist yet (VariableRuntimeDxe dispatches later), so it
  # takes its default path; that path still makes the SCM call, which is the part this boot needs.
  INF Binaries/odin/QcomPkg/Drivers/QcomWDogDxe/QcomWDogDxe.inf

  # Out of APRIORI on 2026-11-07, and this is the placement sheng's working board actually uses:
  # UniXNURamDiskDxe and DarwinBoot appear in its Include/DXE.inc at lines 47 and 50 and in its
  # Include/APRIORI.inc not at all. Listing them here forced both to dispatch at position 29 of a
  # 100-entry APRIORI block, which is ahead of SimpleTextInOutSerial, ConPlatformDxe, ConSplitterDxe
  # and GraphicsConsoleDxe at the very end of the same block - so gST->ConOut was still NULL when
  # DarwinBoot first called Print(), and the panel's last line from that run is the assertion that
  # catches it: "%SER1 [DarwinBoot] UefiLibPrint.c(63): Console = ((void *) 0)".
  # Leaving APRIORI does not weaken the handoff. Both files stay in the volume (Include/DXE.inc),
  # which is what the image-verification rule requires, and the dependency chain now orders them
  # properly: UniXNURamDiskDxe publishes the initrd as BlockIo, PartitionDxe and DiskIoDxe and Fat
  # build the filesystem on it, and DarwinBoot - whose dependency is that filesystem - is dispatched
  # only after the whole APRIORI block has drained, consoles included.
  # INF UniXNUPkg/Driver/UniXNURamDiskDxe/UniXNURamDiskDxe.inf
  # INF DarwinBootPkg/Driver/DarwinBoot.inf

  INF MdeModulePkg/Universal/Disk/DiskIoDxe/DiskIoDxe.inf
  INF MdeModulePkg/Universal/Disk/PartitionDxe/PartitionDxe.inf
  INF MdeModulePkg/Universal/Disk/UnicodeCollation/EnglishDxe/EnglishDxe.inf

  INF Binaries/odin/QcomPkg/Drivers/SdccDxe/SdccDxe.inf
  INF Binaries/odin/QcomPkg/Drivers/UFSDxe/UFSDxe.inf

  INF FatPkg/EnhancedFatDxe/Fat.inf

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
