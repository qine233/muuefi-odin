/**
  odin bring-up trace: a heartbeat and a stage log written where this board can be read back.

  Odin has no host-reachable console during bring-up. The debug UART its own device tree names
  (qcom,qup_uart@98c000) is on internal pins rather than USB, and the panel either shows something or
  shows nothing, which is not a measurement. What the board does keep is its own log: the vendor UEFI
  writes one 64 KiB file per boot into the FAT volume named logfs, and those files survive into
  whichever OS boots next, so a rooted recovery can read a boot that produced no output at all.

  This driver writes to three sinks, because each one fails for a different reason:

  - the file ODIN_UEFI.LOG on the volume that already carries the vendor's UefiLog0.txt, which is the
    full trace but needs the storage stack up and the FAT volume mounted;
  - one non-volatile EFI variable, whose payload is the tail of the same buffer. That needs only the
    variable runtime service, and it lands in the uefivarstore partition (sde60) as plain ASCII, so a
    dd of that partition shows it even when nothing mounted;
  - the panel, through DEBUG. Both of the above need a rooted recovery to read back, which the two
    device runs so far did not have; DEBUG routes to the framebuffer serial port, so every line is
    also drawn where the operator can photograph it, live.

  The instruments read as:

  - the panel - the trace drawn live is the only sink visible before the boot ends; the last `tN`
    tick and the last `Loading driver at ...` line on the panel together name the exact driver that
    stopped the boot.
  - neither sink - this driver never dispatched, or the boot stopped before it could commit anything.
  - variable only - DXE reached this driver and the storage stack never produced a volume.
  - the entry line only - dispatch happened and the boot stopped before a volume mounted.
  - ticks with counts - the firmware was alive at that moment, and the counts say which subsystems
    existed then (BlockIo, SimpleFileSystem, GraphicsOutput, AcpiTable, Smbios).
  - EndOfDxe / ReadyToBoot / BeforeExitBootServices - the three phase milestones, in order; a gap
    after one of them localizes the hang to what ran next rather than to "the firmware did not boot".
  - `fdt handoff:` - the entry-argument HOB read back: the device tree SEC was given, the initrd range
    it declares and whether that range lies in RAM and clear of the firmware volume. This is the line
    that separates "the payload never reached the board" from "it did and nothing read it";
    `no entry HOB` means the SEC patch did not travel with this build.
  - `map=FREE-MEMORY` on that line is the one answer that would mean the payload cannot survive: the
    DXE allocator considers those pages free. `memory map:` next to it gives the size of the problem.

  Writes are bounded deliberately: the volume is chosen by proving it owns the vendor's own log file,
  one file and one variable are used, the buffers are capped, and the heartbeat stops after its tick
  budget so this driver cannot fill the partition it logs to. That budget is also the run's deadline:
  if no ReadyToBoot happened by then the driver flushes once more and resets the board, because a
  bring-up image that cannot be observed must at least be able to come back on its own.
**/

#include <Uefi.h>
#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/DebugLib.h>
#include <Library/FdtLib.h>
#include <Library/HobLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/PcdLib.h>
#include <Library/PrintLib.h>
#include <Library/TimerLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/UefiDriverEntryPoint.h>
#include <Library/UefiLib.h>                     // NEXT_MEMORY_DESCRIPTOR
#include <Library/UefiRuntimeServicesTableLib.h>
#include <Protocol/AcpiTable.h>
#include <Protocol/BlockIo.h>
#include <Guid/FileSystemInfo.h>
#include <Protocol/GraphicsOutput.h>
#include <Protocol/SimpleFileSystem.h>
#include <Protocol/Smbios.h>

#define ODIN_LOG_FILE    L"\\ODIN_UEFI.LOG"
#define ODIN_PROBE_FILE  L"\\UEFILOG0.TXT"
#define ODIN_LOG_MAX     32768
#define ODIN_VAR_MAX     4096
#define ODIN_TICK_BUDGET 300

// EFI_TIMER_PERIODS is not in this basecore's TimerLib header, and the period is a plain 100 ns
// count: 10 000 000 of them is one second, which is the resolution this trace needs.
#define ODIN_TICK_PERIOD  10000000ULL

STATIC EFI_GUID  mOdinTraceGuid = {
  0x6e2f6b4e, 0x9e1d, 0x4f2a, { 0x8f, 0x3c, 0x0a, 0x71, 0xd6, 0xc4, 0xb1, 0x59 }
};

STATIC CHAR8   mLog[ODIN_LOG_MAX];
STATIC UINTN   mLogLength;
STATIC UINT32  mTicks;
STATIC UINT32  mVarWrites;
STATIC BOOLEAN mHandedOff;

// The stride GetMemoryMap reported for the buffer the map helpers walk.
STATIC UINTN   mMapDescriptorSize;

STATIC
VOID
OdinLog (
  IN CONST CHAR8  *Format,
  ...
  )
{
  VA_LIST  Marker;
  UINTN    Written;
  UINTN    Start;

  if (mLogLength + 512 > sizeof (mLog)) {
    return;
  }

  Start = mLogLength;
  VA_START (Marker, Format);
  Written = AsciiVSPrint (mLog + mLogLength, sizeof (mLog) - mLogLength, Format, Marker);
  VA_END (Marker);
  mLogLength += Written;

  // The file and variable sinks both need a rooted recovery to read back, which the two device runs
  // so far did not have. DEBUG routes to the framebuffer serial port, so the same line that goes into
  // the buffer is also drawn on the panel - the only instrument that shows a reset point live.
  DebugPrint (DEBUG_INFO, "%a", mLog + Start);
}

STATIC
UINTN
CountHandles (
  IN EFI_GUID  *Protocol
  )
{
  EFI_HANDLE  *Handles;
  UINTN       Count;

  Handles = NULL;
  Count   = 0;
  if (!EFI_ERROR (gBS->LocateHandleBuffer (ByProtocol, Protocol, NULL, &Count, &Handles))) {
    FreePool (Handles);
  } else {
    Count = 0;
  }

  return Count;
}

/**
  The payload handoff, read from the entry-argument HOB and written once at entry.

  This is the only link in the boot-payload chain the trace can prove by itself. The payload volume is not
  a partition - a ramdisk driver turns the boot image's ramdisk, whose address the applied device
  tree names in /chosen, into a block device - so no BlockIo or SimpleFileSystem count says the
  handoff worked. One line does: the device tree SEC received in x0, whether its header still
  validates, and the initrd range it declares.

  What the live memory map says about a range, in one word.

  This is what the payload's survival turns on, and only the map can answer it: an initrd the map
  calls EfiConventionalMemory is free memory, and the next allocation overwrites the boot image's
  ramdisk before the boot payload consumes it. The board's PcdSystemMemorySize is unset - this generation
  builds its map region by region from MemoryMapLib rather than from one system-memory window - so a
  PCD range check would say the opposite of the truth. Reading the sources says the risk is low: the
  only EfiConventionalMemory entries odin publishes are DXE Heap (60 MiB at 0x9b800000) and DBI Dump,
  which is also why venus carries no "Kernel" reservation and odin copied that. It is still measured
  and printed, because a run has to prove it rather than inherit it.
**/
STATIC
EFI_MEMORY_DESCRIPTOR *
MapCapture (
  OUT UINTN  *Count
  )
{
  EFI_MEMORY_DESCRIPTOR  *Map;
  EFI_STATUS             Status;
  UINT32                 Version;
  UINTN                  Size;
  UINTN                  DescriptorSize;
  UINTN                  Key;

  Map            = NULL;
  Size           = 0;
  DescriptorSize = 0;
  Version        = 0;
  *Count         = 0;

  Status = gBS->GetMemoryMap (&Size, Map, &Key, &DescriptorSize, &Version);
  if (Status != EFI_BUFFER_TOO_SMALL) {
    return NULL;
  }

  // Room for descriptors an allocation between the two calls could add.
  Size += 4 * DescriptorSize;
  Map = AllocatePool (Size);
  if (Map == NULL) {
    return NULL;
  }

  Status = gBS->GetMemoryMap (&Size, Map, &Key, &DescriptorSize, &Version);
  if (EFI_ERROR (Status)) {
    FreePool (Map);
    return NULL;
  }

  mMapDescriptorSize = DescriptorSize;
  *Count             = Size / DescriptorSize;
  return Map;
}

STATIC
UINT64
MapConventionalBytes (
  IN EFI_MEMORY_DESCRIPTOR  *Map,
  IN UINTN                  Count
  )
{
  UINT64  Bytes;
  UINTN   Index;

  Bytes = 0;
  for (Index = 0; Index < Count; Index++) {
    if (Map->Type == EfiConventionalMemory) {
      Bytes += Map->NumberOfPages * EFI_PAGE_SIZE;
    }

    Map = NEXT_MEMORY_DESCRIPTOR (Map, mMapDescriptorSize);
  }

  return Bytes;
}

STATIC
CONST CHAR8 *
MapRangeState (
  IN EFI_MEMORY_DESCRIPTOR  *Map,
  IN UINTN                  Count,
  IN UINT64                 Start,
  IN UINT64                 End
  )
{
  UINT64  Base;
  UINT64  Top;
  BOOLEAN Free;
  BOOLEAN Used;
  UINTN   Index;

  if (End <= Start) {
    return "none";
  }

  Free = FALSE;
  Used = FALSE;
  for (Index = 0; Index < Count; Index++) {
    Base = Map->PhysicalStart;
    Top  = Base + Map->NumberOfPages * EFI_PAGE_SIZE;
    if ((Start < Top) && (End > Base)) {
      if (Map->Type == EfiConventionalMemory) {
        Free = TRUE;
      } else {
        Used = TRUE;
      }
    }

    Map = NEXT_MEMORY_DESCRIPTOR (Map, mMapDescriptorSize);
  }

  return Free ? "FREE-MEMORY" : (Used ? "reserved" : "not-in-map");
}

STATIC
UINT64
FdtCells (
  IN CONST VOID  *Data,
  IN INT32       Length
  )
{
  if (Length == sizeof (UINT64)) {
    return Fdt64ToCpu (ReadUnaligned64 ((CONST UINT64 *)Data));
  }

  return Fdt32ToCpu (ReadUnaligned32 ((CONST UINT32 *)Data));
}

STATIC
VOID
LogFdtHandoff (VOID)
{
  EFI_HOB_GUID_TYPE      *Hob;
  EFI_MEMORY_DESCRIPTOR  *Map;
  UINTN                  Count;
  UINT64                 Fdt;
  UINT64                 FdBase;
  UINT64                 FdEnd;
  INT32                  Chosen;
  CONST VOID             *Prop;
  INT32                  Length;
  UINT64                 Start;
  UINT64                 End;

  Hob = GetFirstGuidHob (&gSiliciumEntryArgHobGuid);
  if ((Hob == NULL) || (GET_GUID_HOB_DATA_SIZE (Hob) < sizeof (UINT64))) {
    OdinLog ("fdt handoff: no entry HOB\n");
    return;
  }

  Fdt = ReadUnaligned64 ((CONST UINT64 *)GET_GUID_HOB_DATA (Hob));
  if ((Fdt == 0) || (FdtCheckHeader ((VOID *)(UINTN)Fdt) != 0)) {
    OdinLog ("fdt handoff: 0x%lx is not a device tree\n", Fdt);
    return;
  }

  Start = 0;
  End   = 0;
  Chosen = FdtPathOffset ((VOID *)(UINTN)Fdt, "/chosen");
  if (Chosen >= 0) {
    Prop = FdtGetProp ((VOID *)(UINTN)Fdt, Chosen, "linux,initrd-start", &Length);
    if ((Prop != NULL) && ((Length == 4) || (Length == 8))) {
      Start = FdtCells (Prop, Length);
      Prop  = FdtGetProp ((VOID *)(UINTN)Fdt, Chosen, "linux,initrd-end", &Length);
      if ((Prop != NULL) && ((Length == 4) || (Length == 8))) {
        End = FdtCells (Prop, Length);
      }
    }
  }

  // A ramdisk inside the firmware volume would be overwritten by BootShim's own copy of the FD;
  // that one range is a real PCD of this module, so it is stated rather than measured.
  FdBase = FixedPcdGet64 (PcdFdBaseAddress);
  FdEnd  = FdBase + FixedPcdGet32 (PcdFdSize);

  Count = 0;
  Map   = MapCapture (&Count);

  OdinLog (
    "fdt handoff: dtb=0x%lx size=%u chosen=%a initrd=0x%lx-0x%lx map=%a fd=%a\n",
    Fdt,
    (UINT32)FdtTotalSize ((VOID *)(UINTN)Fdt),
    (Chosen >= 0) ? "yes" : "no",
    Start,
    End,
    (Map != NULL) ? MapRangeState (Map, Count, Start, End) : "map-unknown",
    ((Start < FdEnd) && (End > FdBase)) ? "OVERLAPS" : "clear"
    );

  if (Map != NULL) {
    OdinLog ("memory map: %u descriptors, %lu MiB free\n",
             (UINT32)Count, MapConventionalBytes (Map, Count) / 0x100000);
    FreePool (Map);
  }
}

STATIC
VOID
AppendStateLine (
  IN CONST CHAR8  *Stage
  )
{
  VOID                    *Instance;
  CONST CHAR16            *Version;

  Instance = NULL;
  gBS->LocateProtocol (&gEfiAcpiTableProtocolGuid, NULL, &Instance);

  Version = PcdGetPtr (PcdFirmwareVersionString);
  if ((Version == NULL) || (Version[0] == 0)) {
    Version = L"unset";
  }

  OdinLog (
    "t%u %a blockio=%u fs=%u gop=%u acpi=%a smbios=%a var=%u perf=0x%lx uefiver=%s\n",
    mTicks,
    Stage,
    (UINT32)CountHandles (&gEfiBlockIoProtocolGuid),
    (UINT32)CountHandles (&gEfiSimpleFileSystemProtocolGuid),
    (UINT32)CountHandles (&gEfiGraphicsOutputProtocolGuid),
    (Instance != NULL) ? "yes" : "no",
    EFI_ERROR (gBS->LocateProtocol (&gEfiSmbiosProtocolGuid, NULL, &Instance)) ? "no" : "yes",
    mVarWrites,
    GetPerformanceCounter (),
    Version
    );
}

/**
  What the rest of the boot needs to know is not only that a volume exists but which ones the storage
  stack produced, so the labels are recorded once at entry. Capped, and every failure is a line of
  its own rather than a reason to stop looking.
**/
STATIC
VOID
LogVolumeCensus (
  VOID
  )
{
  EFI_STATUS                    Status;
  EFI_SIMPLE_FILE_SYSTEM_PROTOCOL  *FileSystem;
  EFI_FILE_SYSTEM_INFO          *Info;
  EFI_HANDLE                    *Handles;
  EFI_FILE                      *Dir;
  UINTN                         Count;
  UINTN                         Index;
  UINTN                         InfoSize;

  Handles = NULL;
  Count   = 0;
  Status  = gBS->LocateHandleBuffer (
                   ByProtocol, &gEfiSimpleFileSystemProtocolGuid, NULL, &Count, &Handles);
  if (EFI_ERROR (Status)) {
    OdinLog ("no simple file systems (%r)\n", Status);
    return;
  }

  for (Index = 0; Index < Count && Index < 8; Index++) {
    EFI_STATUS  OpenStatus;
    EFI_STATUS  InfoStatus;

    FileSystem = NULL;
    if (EFI_ERROR (gBS->HandleProtocol (Handles[Index], &gEfiSimpleFileSystemProtocolGuid, (VOID **)&FileSystem))) {
      continue;
    }

    Dir        = NULL;
    OpenStatus = FileSystem->OpenVolume (FileSystem, &Dir);
    if (EFI_ERROR (OpenStatus)) {
      OdinLog ("fs[%u] open=%r\n", (UINT32)Index, OpenStatus);
      continue;
    }

    InfoSize   = sizeof (EFI_FILE_SYSTEM_INFO) + 8;
    Info       = AllocateZeroPool (InfoSize);
    InfoStatus = EFI_OUT_OF_RESOURCES;
    if (Info != NULL) {
      InfoStatus = Dir->GetInfo (Dir, &gEfiFileSystemInfoGuid, &InfoSize, Info);
    }

    if (!EFI_ERROR (InfoStatus)) {
      OdinLog ("fs[%u] label=%s ro=%a\n", (UINT32)Index, Info->VolumeLabel,
               Info->ReadOnly ? "yes" : "no");
    } else {
      OdinLog ("fs[%u] info=%r\n", (UINT32)Index, InfoStatus);
    }

    if (Info != NULL) {
      FreePool (Info);
    }

    Dir->Close (Dir);
  }

  FreePool (Handles);
}

STATIC
EFI_STATUS
FindLogVolume (
  OUT EFI_FILE  **Root
  )
{
  EFI_STATUS                    Status;
  EFI_SIMPLE_FILE_SYSTEM_PROTOCOL  *FileSystem;
  EFI_FILE_SYSTEM_INFO          *Info;
  EFI_HANDLE                    *Handles;
  EFI_FILE                      *Dir;
  EFI_FILE                      *Probe;
  UINTN                         Count;
  UINTN                         Index;
  UINTN                         InfoSize;

  Handles = NULL;
  Status  = gBS->LocateHandleBuffer (
                   ByProtocol, &gEfiSimpleFileSystemProtocolGuid, NULL, &Count, &Handles);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  for (Index = 0; Index < Count; Index++) {
    Status = gBS->HandleProtocol (Handles[Index], &gEfiSimpleFileSystemProtocolGuid, (VOID **)&FileSystem);
    if (EFI_ERROR (Status)) {
      continue;
    }

    Dir = NULL;
    if (EFI_ERROR (FileSystem->OpenVolume (FileSystem, &Dir))) {
      continue;
    }

    Probe  = NULL;
    Status = Dir->Open (Dir, &Probe, ODIN_PROBE_FILE, EFI_FILE_MODE_READ, 0);
    if (!EFI_ERROR (Status)) {
      Probe->Close (Probe);
      InfoSize = sizeof (EFI_FILE_SYSTEM_INFO) + 8;
      Info     = AllocateZeroPool (InfoSize);
      if ((Info != NULL) && !EFI_ERROR (Dir->GetInfo (Dir, &gEfiFileSystemInfoGuid, &InfoSize, Info))) {
        OdinLog ("log volume label=%s\n", Info->VolumeLabel);
      }

      if (Info != NULL) {
        FreePool (Info);
      }

      FreePool (Handles);
      *Root = Dir;
      return EFI_SUCCESS;
    }

    Dir->Close (Dir);
  }

  FreePool (Handles);
  return EFI_NOT_FOUND;
}

STATIC
EFI_STATUS
OdinLogFileFlush (
  VOID
  )
{
  EFI_STATUS  Status;
  EFI_FILE    *Root;
  EFI_FILE    *File;
  UINTN       Written;

  Root   = NULL;
  File   = NULL;
  Status = FindLogVolume (&Root);
  if (EFI_ERROR (Status)) {
    return Status;
  }

  // Delete and recreate rather than truncate: EFI_FILE_PROTOCOL has no SetSize, and a snapshot file
  // that can only shrink would keep stale bytes from an earlier boot behind it.
  Status = Root->Open (Root, &File, ODIN_LOG_FILE, EFI_FILE_MODE_READ | EFI_FILE_MODE_WRITE, 0);
  if (!EFI_ERROR (Status)) {
    File->Delete (File);          // Delete closes the handle
    File = NULL;
  }

  Status = Root->Open (
                   Root, &File, ODIN_LOG_FILE,
                   EFI_FILE_MODE_READ | EFI_FILE_MODE_WRITE | EFI_FILE_MODE_CREATE, 0);
  if (!EFI_ERROR (Status)) {
    Written = mLogLength;
    Status  = File->Write (File, &Written, mLog);
  }

  if (File != NULL) {
    File->Flush (File);
    File->Close (File);
  }

  Root->Close (Root);
  return Status;
}

/**
  What this port's BDS would try to boot. The payload volume is reached through a Boot#### option, so
  the difference between "no boot option" and "an option that points nowhere" is visible here rather
  than being inferred from the reset.
**/
STATIC
VOID
LogBootOptions (
  VOID
  )
{
  EFI_STATUS        Status;
  UINTN             OrderSize;
  UINT16            *Order;
  UINTN             Index;
  UINT32            Attributes;
  CHAR16            Name[10];
  UINT8             Option[512];
  UINTN             OptionSize;

  OrderSize = 0;
  Status    = gRT->GetVariable (L"BootOrder", &gEfiGlobalVariableGuid, NULL, &OrderSize, NULL);
  if ((Status != EFI_SUCCESS) && (Status != EFI_BUFFER_TOO_SMALL)) {
    OdinLog ("BootOrder=%r\n", Status);
    return;
  }

  Order = AllocateZeroPool (OrderSize);
  if (Order == NULL) {
    return;
  }

  Status = gRT->GetVariable (L"BootOrder", &gEfiGlobalVariableGuid, NULL, &OrderSize, Order);
  if (EFI_ERROR (Status)) {
    OdinLog ("BootOrder read=%r\n", Status);
    FreePool (Order);
    return;
  }

  OdinLog ("BootOrder %u entries\n", (UINT32)(OrderSize / sizeof (UINT16)));
  for (Index = 0; Index < OrderSize / sizeof (UINT16) && Index < 8; Index++) {
    UnicodeSPrint (Name, sizeof (Name), L"Boot%04x", Order[Index]);
    OptionSize = sizeof (Option);
    Status     = gRT->GetVariable (Name, &gEfiGlobalVariableGuid, &Attributes, &OptionSize, Option);
    if (Status == EFI_SUCCESS) {
      // This basecore's EFI_LOAD_OPTION carries only the two fixed fields, so the variable-length
      // tail is read at its offset rather than through the struct.
      OdinLog ("  %s attr=0x%x size=%u desc=%s\n", Name, *(UINT32 *)Option, (UINT32)OptionSize,
               (CONST CHAR16 *)(Option + sizeof (UINT32) + sizeof (UINT16)));
    } else {
      OdinLog ("  %s=%r\n", Name, Status);
    }
  }

  FreePool (Order);
}

/**
  The second sink, for the case where the storage stack never produces a volume. The variable's
  payload is the tail of the buffer because the tail is what holds the last stage reached, and the
  entry line is repeated in front of it so a truncated read still identifies the build.
**/
STATIC
EFI_STATUS
OdinLogVarFlush (
  VOID
  )
{
  CHAR8   Tail[ODIN_VAR_MAX];
  UINTN   CopyLength;
  UINTN   HeaderLength;

  HeaderLength = AsciiSPrint (
                   Tail, sizeof (Tail),
                   "odin trace tail of %u bytes, ticks=%u\n",
                   (UINT32)mLogLength, mTicks
                   );
  CopyLength = mLogLength;
  if (CopyLength > sizeof (Tail) - HeaderLength - 1) {
    CopyLength = sizeof (Tail) - HeaderLength - 1;
  }

  CopyMem (Tail + HeaderLength, mLog + (mLogLength - CopyLength), CopyLength);
  Tail[HeaderLength + CopyLength] = 0;

  mVarWrites++;
  return gRT->SetVariable (
                L"OdinBringupTrace", &mOdinTraceGuid,
                EFI_VARIABLE_NON_VOLATILE | EFI_VARIABLE_BOOTSERVICE_ACCESS | EFI_VARIABLE_RUNTIME_ACCESS,
                HeaderLength + CopyLength + 1, Tail
                );
}

STATIC
VOID
OdinLogFlush (
  VOID
  )
{
  EFI_STATUS  FileStatus;
  EFI_STATUS  VarStatus;

  FileStatus = OdinLogFileFlush ();
  if (EFI_ERROR (FileStatus)) {
    VarStatus = OdinLogVarFlush ();
    if (mLogLength + 128 < sizeof (mLog)) {
      OdinLog ("flush file=%r var=%r fs=%u\n", FileStatus, VarStatus,
               (UINT32)CountHandles (&gEfiSimpleFileSystemProtocolGuid));
    }
  }
}

STATIC
VOID
EFIAPI
OdinTick (
  IN EFI_EVENT  Event,
  IN VOID       *Context
  )
{
  mTicks++;
  AppendStateLine ("tick");
  OdinLogFlush ();

  if (mTicks >= ODIN_TICK_BUDGET) {
    gBS->SetTimer (Event, TimerCancel, 0);
    gBS->CloseEvent (Event);
    // An unattended bring-up run has to come back by itself. If nothing has reached ReadyToBoot by
    // the end of the budget, this boot is going to sit at a menu or a hang that no host can reach -
    // the panel cannot be read over USB and the recovery kernel has no /dev/mem - so the trace is
    // flushed and the board is reset, which returns it to fastboot and leaves the file behind.
    if (!mHandedOff) {
      OdinLog ("budget reached without ReadyToBoot; resetting\n");
      OdinLogFlush ();
      gRT->ResetSystem (EfiResetCold, EFI_SUCCESS, 0, NULL);
    }
  }
}

STATIC
VOID
EFIAPI
OdinEndOfDxe (
  IN EFI_EVENT  Event,
  IN VOID       *Context
  )
{
  gBS->CloseEvent (Event);
  mTicks++;
  AppendStateLine ("EndOfDxe");
  OdinLogFlush ();
}

STATIC
VOID
EFIAPI
OdinReadyToBoot (
  IN EFI_EVENT  Event,
  IN VOID       *Context
  )
{
  gBS->CloseEvent (Event);
  mHandedOff = TRUE;
  mTicks++;
  AppendStateLine ("ReadyToBoot");
  OdinLogFlush ();
}

/**
  The last line a firmware that hands off to an operating system can write. Whatever the payload does
  after this is not this driver's view, so the difference between "no ReadyToBoot" and "ExitBootServices
  recorded" is the difference between the firmware never choosing a boot option and the OS taking over.
**/
STATIC
VOID
EFIAPI
OdinBeforeExitBootServices (
  IN EFI_EVENT  Event,
  IN VOID       *Context
  )
{
  gBS->CloseEvent (Event);
  mHandedOff = TRUE;
  mTicks++;
  AppendStateLine ("BeforeExitBootServices");
  OdinLogFlush ();
}

STATIC
EFI_STATUS
RegisterPhase (
  IN EFI_GUID          *EventGuid,
  IN EFI_EVENT_NOTIFY  Notify
  )
{
  // ReadyToBoot, EndOfDxe and BeforeExitBootServices are event groups the core signals with
  // SignalEvent, not protocols anyone installs, so a RegisterProtocolNotify on them never fires. The
  // milestones have to be hooked with CreateEventEx on the group GUID instead.
  return gBS->CreateEventEx (EVT_NOTIFY_SIGNAL, TPL_CALLBACK, Notify, NULL, EventGuid, NULL);
}

EFI_STATUS
EFIAPI
OdinBringupLogEntry (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_EVENT  Event;

  mLogLength = AsciiSPrint (
                   mLog, sizeof (mLog),
                   "odin bringup trace\nbuilt %a %a\nfd=0x%lx+0x%x\n",
                   __DATE__, __TIME__,
                   (UINT64)FixedPcdGet64 (PcdFdBaseAddress), (UINT64)FixedPcdGet32 (PcdFdSize)
                   );
  AppendStateLine ("entry");
  LogFdtHandoff ();
  LogVolumeCensus ();
  LogBootOptions ();
  OdinLogFlush ();

  Event = NULL;
  if (!EFI_ERROR (gBS->CreateEvent (EVT_TIMER | EVT_NOTIFY_SIGNAL, TPL_CALLBACK, OdinTick, NULL, &Event))) {
    gBS->SetTimer (Event, TimerPeriodic, ODIN_TICK_PERIOD);   // 1 s, in 100 ns units
  }

  RegisterPhase (&gEfiEndOfDxeEventGroupGuid, OdinEndOfDxe);
  RegisterPhase (&gEfiEventReadyToBootGuid, OdinReadyToBoot);
  RegisterPhase (&gEfiEventBeforeExitBootServicesGuid, OdinBeforeExitBootServices);

  return EFI_SUCCESS;
}
