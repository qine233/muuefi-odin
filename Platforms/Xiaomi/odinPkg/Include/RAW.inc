##
#  odin (SM8350-AC) raw payload files: panel descriptions and configuration blobs for the
#  firmware volume. Every entry carries the GUID the stock volume gives the same file, so the
#  built FV matches the one already flashed on this board.
#
#  Source: scripts/import-odin-uefi.py, which slices the EDK II volume out of this unit's own
#  xbl image (facts/xbl_a.img, sha256 14ef0bd648b68f476a6cc4aed49453e5476c1375017da9e8d2940e03ef225264,
#  volume at 0x93000, 2564096 bytes), unpacks it with the pinned UEFIExtract A76 and writes
#  Binaries/odin in the firmware checkout. The extracted bytes stay outside Git; run the script
#  before a firmware build.
#
#  The panel is this board's: the device tree node qcom,mdss_dsi_k8_42_02_0a_dsc_cmd names the
#  same k8 42 02 0a panel the XML describes (1080x2400, 24 bpp, DSC 1.1, command mode, 60 Hz at
#  1100000000 bit-clock). Panel_K8_42_02_0a_amoled_dsc_cmd.xml is the only member of the
#  46-description set that belongs to odin; the others stay in the extracted tree, out of the volume.
#
#  The extracted tree also holds uefiplat.cfg, BDS_Menu.cfg and logo1.bmp. They stay out of the
#  volume: the platform description here comes from Library/ConfigurationMapLib, and venus keeps
#  the same three files out for the same reason.
##

  FILE FREEFORM = 21E9BDD9-6C3F-4F10-84A5-BBEC322741F1 {
    SECTION UI = "uefipil.cfg"
    SECTION RAW = Binaries/odin/RawFiles/uefipil.cfg
  }

  FILE FREEFORM = 45FE4B7C-150C-45DA-A021-4BEB2048EC6F {
    SECTION UI = "QcomChargerCfg.cfg"
    SECTION RAW = Binaries/odin/RawFiles/QcomChargerCfg.cfg
  }

  FILE FREEFORM = F780C779-DD7C-47CD-BD1A-5EB414C51704 {
    SECTION UI = "BATTERY.PROVISION"
    SECTION RAW = Binaries/odin/RawFiles/BATTERY.PROVISION
  }

  FILE FREEFORM = A1E235DE-E825-4591-9623-C43175811826 {
    SECTION UI = "SecParti.cfg"
    SECTION RAW = Binaries/odin/RawFiles/SecParti.cfg
  }

!if $(USE_CUSTOM_DISPLAY_DRIVER) == 1
  FILE FREEFORM = 6FF4EF1B-166B-4D80-B27D-4A31E6D3B298 {
    SECTION UI = "Panel_K8_42_02_0a_amoled_dsc_cmd.xml"
    SECTION RAW = Binaries/odin/RawFiles/Panel_K8_42_02_0a_amoled_dsc_cmd.xml
  }
!endif
