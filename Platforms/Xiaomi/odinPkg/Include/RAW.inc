##
#  odin (SM8350-AC) raw payload files: panel descriptions for the custom display driver.
#  Inert while USE_CUSTOM_DISPLAY_DRIVER = 0 in odin.dsc, which is the current state because
#  the XML set below does not exist yet - venus ships truly_ panel descriptions and those are
#  not this board's panel.
#
#  To generate them, transcribe display/dsi-panel-k8-42-02-0a-dsc-cmd.dtsi from
#  Inkypen79/kernel_xiaomi_odin@lineage-23.2. The values this port has already verified and
#  recorded (UniXNU-odin/FACTS.md) are: name "xiaomi 42 02 0a cmd mode dsc dsi panel",
#  command mode, 24 bpp, 1080x2400, 60 Hz porch 40/20/10/2000/2704/2 at 1100000000 Hz,
#  90 Hz and 120 Hz changing only v-back and v-front porch (1000/1336 and 500/652),
#  DSC 1.1 with slice 1080x12, 2 slices per packet, 10 bits per component, 8 bits per pixel,
#  burst mode, topology <1 1 1>, backlight over DCS in the range 2..4095, TE on gpio 82,
#  reset on gpio 24, and supplies vddio via display_prim_vddi (gpio 42), vddd via
#  display_prim_vddd (gpio 83) and avdd from L13C.
##

!if $(USE_CUSTOM_DISPLAY_DRIVER) == 1
  # Add one entry per generated description and keep the GUIDs unique per file.
  # FILE FREEFORM = <generated> {
  #   SECTION UI = "Panel_k8_42_02_0a_dsc_cmd.xml"
  #   SECTION RAW = Binaries/odin/RawFiles/Panel_k8_42_02_0a_dsc_cmd.xml
  # }
!endif
