#include <Uefi.h>
#include <Guid/EventGroup.h>
#include <Library/IoLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Protocol/EFIClock.h>

STATIC EFI_STATUS EFIAPI StubGetId (IN EFI_CLOCK_PROTOCOL *This, IN CONST CHAR8 *Name, OUT UINTN *Id) {
  if (Id != NULL) { *Id = 1; }
  return EFI_SUCCESS;
}

STATIC EFI_STATUS EFIAPI StubEnableDisable (IN EFI_CLOCK_PROTOCOL *This, IN UINTN Id) {
  return EFI_SUCCESS;
}

STATIC EFI_STATUS EFIAPI StubIsEnabledOn (IN EFI_CLOCK_PROTOCOL *This, IN UINTN Id, OUT BOOLEAN *Flag) {
  if (Flag != NULL) { *Flag = TRUE; }
  return EFI_SUCCESS;
}

STATIC EFI_STATUS EFIAPI StubSetFreqHz (IN EFI_CLOCK_PROTOCOL *This, IN UINTN Id, IN UINT32 Freq, IN EFI_CLOCK_FREQUENCY_TYPE Match, OUT UINT32 *ResultFreq) {
  if (ResultFreq != NULL) { *ResultFreq = Freq; }
  return EFI_SUCCESS;
}

STATIC EFI_STATUS EFIAPI StubGetFreqHz (IN EFI_CLOCK_PROTOCOL *This, IN UINTN Id, OUT UINT32 *FreqHz) {
  if (FreqHz != NULL) { *FreqHz = 19200000; }
  return EFI_SUCCESS;
}

STATIC EFI_STATUS EFIAPI StubMeasureFreqHz (IN EFI_CLOCK_PROTOCOL *This, IN UINTN Id, IN UINTN DebugMuxSel, OUT UINT32 *FreqHz) {
  if (FreqHz != NULL) { *FreqHz = 19200000; }
  return EFI_SUCCESS;
}

STATIC EFI_STATUS EFIAPI StubSelectExtSrc (IN EFI_CLOCK_PROTOCOL *This, IN UINTN Id, IN UINT32 FreqHz, IN UINT32 Source, IN UINT32 Divider, IN UINT32 M, IN UINT32 N, IN UINT32 TwoD) {
  return EFI_SUCCESS;
}

STATIC EFI_STATUS EFIAPI StubNoArg (IN EFI_CLOCK_PROTOCOL *This) {
  return EFI_SUCCESS;
}

STATIC EFI_STATUS EFIAPI StubSetDivider (IN EFI_CLOCK_PROTOCOL *This, IN UINTN Id, IN UINT32 Divider) {
  return EFI_SUCCESS;
}

STATIC EFI_STATUS EFIAPI StubReset (IN EFI_CLOCK_PROTOCOL *This, IN UINTN Id, IN EFI_CLOCK_RESET_TYPE eReset) {
  return EFI_SUCCESS;
}

STATIC EFI_STATUS EFIAPI StubInvert (IN EFI_CLOCK_PROTOCOL *This, IN UINTN Id, IN BOOLEAN Invert) {
  return EFI_SUCCESS;
}

STATIC EFI_STATUS EFIAPI StubCpuU32Out (IN EFI_CLOCK_PROTOCOL *This, IN UINT32 Cpu, OUT UINT32 *Out) {
  if (Out != NULL) { *Out = 0; }
  return EFI_SUCCESS;
}

STATIC EFI_STATUS EFIAPI StubCpuPerfFreq (IN EFI_CLOCK_PROTOCOL *This, IN UINT32 Cpu, IN UINT32 Perf, OUT UINT32 *Freq, OUT UINT32 *Volt) {
  if (Freq != NULL) { *Freq = 1804800000; }
  if (Volt != NULL) { *Volt = 800000; }
  return EFI_SUCCESS;
}

STATIC EFI_STATUS EFIAPI StubSetCpuU32 (IN EFI_CLOCK_PROTOCOL *This, IN UINT32 Cpu, IN UINT32 Val, OUT UINT32 *Out) {
  if (Out != NULL) { *Out = Val; }
  return EFI_SUCCESS;
}

STATIC EFI_STATUS EFIAPI StubGetCpuFreqPlan (IN EFI_CLOCK_PROTOCOL *This, IN UINT32 Cpu, IN EFI_CLOCK_FREQ_PLAN_TYPE *Plan, IN UINT32 Size) {
  return EFI_SUCCESS;
}

STATIC EFI_CLOCK_PROTOCOL mClockStubProtocol = {
  EFI_CLOCK_PROTOCOL_VERSION,
  StubGetId,
  StubEnableDisable,
  StubEnableDisable,
  StubIsEnabledOn,
  StubIsEnabledOn,
  StubSetFreqHz,
  StubGetFreqHz,
  StubGetFreqHz,
  StubSelectExtSrc,
  StubGetId,
  StubEnableDisable,
  StubEnableDisable,
  StubNoArg,
  StubNoArg,
  StubSetDivider,
  StubReset,
  StubCpuU32Out,
  StubCpuU32Out,
  StubCpuPerfFreq,
  StubSetCpuU32,
  StubCpuU32Out,
  StubCpuU32Out,
  StubGetCpuFreqPlan,
  StubSetCpuU32,
  StubCpuU32Out,
  StubNoArg,
  StubGetId,
  StubReset,
  StubInvert,
  StubMeasureFreqHz,
  StubGetId
};

STATIC EFI_GUID  mQcomInitUsbCtrlEventGuid = {
  0x1c0cffce, 0xfc8d, 0x4e44, { 0x8c, 0x78, 0x9c, 0x9e, 0x5b, 0x53, 0x0d, 0x36 }
};

STATIC BOOLEAN   mUsbStarted = FALSE;

STATIC
VOID
EFIAPI
DummyNotify (
  IN EFI_EVENT  Event,
  IN VOID       *Context
  )
{
}

STATIC
VOID
EFIAPI
OnReadyToBootStartUsbHost (
  IN EFI_EVENT  Event,
  IN VOID       *Context
  )
{
  EFI_EVENT  TriggerEvent;

  if (mUsbStarted) {
    return;
  }
  mUsbStarted = TRUE;

  if (!EFI_ERROR (gBS->CreateEventEx (
                         EVT_NOTIFY_SIGNAL,
                         TPL_CALLBACK,
                         DummyNotify,
                         NULL,
                         &mQcomInitUsbCtrlEventGuid,
                         &TriggerEvent
                         )))
  {
    gBS->SignalEvent (TriggerEvent);
    gBS->CloseEvent (TriggerEvent);
  }

  /* Ensure DWC3 primary controller (0x0A600000) is forced into Host mode (PRTCAPDIR=1)
   * so Windows inbox usbxhci.sys (PNP0D10) can bring up the root hub immediately. */
  gBS->Stall (200000);
  {
    UINT32 Gctl = MmioRead32 (0x0A60C110UL);
    Gctl &= ~(3u << 12);
    Gctl |=  (1u << 12); /* PRTCAPDIR = HOST (1) */
    MmioWrite32 (0x0A60C110UL, Gctl);
  }
}

EFI_STATUS
EFIAPI
OdinUsbHostDxeEntry (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_HANDLE  Handle = NULL;
  EFI_EVENT   ReadyToBootEvent;
  EFI_STATUS  Status;

  Status = gBS->InstallMultipleProtocolInterfaces (
                  &Handle,
                  &gEfiClockProtocolGuid,
                  &mClockStubProtocol,
                  NULL
                  );

  gBS->CreateEventEx (
         EVT_NOTIFY_SIGNAL,
         TPL_CALLBACK,
         OnReadyToBootStartUsbHost,
         NULL,
         &gEfiEventReadyToBootGuid,
         &ReadyToBootEvent
         );

  return Status;
}
