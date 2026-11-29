/** @file
  Publish safe free DRAM below 10 GiB from ABL's live FDT into the UEFI GCD.
  This optional bring-up driver is not part of the default firmware image.
**/

#include <Uefi.h>
#include <Guid/EventGroup.h>
#include <Library/BaseLib.h>
#include <Library/BaseMemoryLib.h>
#include <Library/DebugLib.h>
#include <Library/DxeServicesTableLib.h>
#include <Library/FdtLib.h>
#include <Library/HobLib.h>
#include <Library/IoLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/PrintLib.h>
#include <Library/TimerLib.h>
#include <Library/UefiBootServicesTableLib.h>

#define MAX_RANGES      64
#define MIN_PIECE_SIZE  SIZE_16MB
#define ADD_LIMIT       SIZE_2GB
#define ADD_BELOW       0x280000000ULL

typedef struct {
  UINT64  Base;
  UINT64  End;
} RANGE;

STATIC
UINT64
ReadCells (
  IN CONST VOID  *Data,
  IN UINT32      Cells
  )
{
  if (Cells == 2) {
    return Fdt64ToCpu (ReadUnaligned64 (Data));
  }

  return Fdt32ToCpu (ReadUnaligned32 (Data));
}

STATIC
UINT32
GetCells (
  IN CONST VOID   *Fdt,
  IN INT32        Node,
  IN CONST CHAR8  *Name,
  IN UINT32       Default
  )
{
  CONST VOID  *Prop;
  INT32       Length;

  Prop = FdtGetProp (Fdt, Node, Name, &Length);
  if ((Prop == NULL) || (Length != sizeof (UINT32))) {
    return Default;
  }

  return Fdt32ToCpu (ReadUnaligned32 (Prop));
}

STATIC
UINTN
CollectReg (
  IN     CONST VOID  *Fdt,
  IN     INT32       Node,
  IN     UINT32      AddressCells,
  IN     UINT32      SizeCells,
  IN OUT RANGE       *Ranges,
  IN     UINTN       Count
  )
{
  CONST UINT8  *Reg;
  INT32        Length;
  UINT32       Entry;
  INT32        Offset;
  UINT64       Base;
  UINT64       Size;

  Reg = FdtGetProp (Fdt, Node, "reg", &Length);
  if (Reg == NULL) {
    return Count;
  }

  Entry = (AddressCells + SizeCells) * sizeof (UINT32);
  for (Offset = 0; (Offset + (INT32)Entry <= Length) && (Count < MAX_RANGES); Offset += Entry) {
    Base = ReadCells (Reg + Offset, AddressCells);
    Size = ReadCells (Reg + Offset + AddressCells * sizeof (UINT32), SizeCells);
    if ((Size != 0) && (Base + Size > Base)) {
      Ranges[Count].Base = Base;
      Ranges[Count].End  = Base + Size;
      Count++;
    }
  }

  return Count;
}

STATIC
BOOLEAN
GetInitrd (
  IN  CONST VOID  *Fdt,
  OUT RANGE       *Initrd
  )
{
  INT32       Chosen;
  CONST VOID  *StartProp;
  CONST VOID  *EndProp;
  INT32       StartLength;
  INT32       EndLength;

  Chosen = FdtPathOffset (Fdt, "/chosen");
  if (Chosen < 0) {
    return FALSE;
  }

  StartProp = FdtGetProp (Fdt, Chosen, "linux,initrd-start", &StartLength);
  EndProp   = FdtGetProp (Fdt, Chosen, "linux,initrd-end", &EndLength);
  if ((StartProp == NULL) || (EndProp == NULL) ||
      ((StartLength != 4) && (StartLength != 8)) || ((EndLength != 4) && (EndLength != 8)))
  {
    return FALSE;
  }

  Initrd->Base = ReadCells (StartProp, StartLength / 4);
  Initrd->End  = ReadCells (EndProp, EndLength / 4);
  return Initrd->End > Initrd->Base;
}

STATIC
UINTN
Subtract (
  IN OUT RANGE  *Pieces,
  IN     UINTN  Count,
  IN     RANGE  Cut
  )
{
  UINTN  Index;
  UINTN  Result;
  RANGE  Out[MAX_RANGES];

  Result = 0;
  for (Index = 0; Index < Count; Index++) {
    if ((Cut.End <= Pieces[Index].Base) || (Cut.Base >= Pieces[Index].End)) {
      if (Result < MAX_RANGES) {
        Out[Result++] = Pieces[Index];
      }

      continue;
    }

    if ((Cut.Base > Pieces[Index].Base) && (Result < MAX_RANGES)) {
      Out[Result].Base = Pieces[Index].Base;
      Out[Result].End  = Cut.Base;
      Result++;
    }

    if ((Cut.End < Pieces[Index].End) && (Result < MAX_RANGES)) {
      Out[Result].Base = Cut.End;
      Out[Result].End  = Pieces[Index].End;
      Result++;
    }
  }

  CopyMem (Pieces, Out, Result * sizeof (RANGE));
  return Result;
}

STATIC
VOID
AddMemory (
  IN CONST VOID  *Fdt
  )
{
  EFI_STATUS                       Status;
  EFI_GCD_MEMORY_SPACE_DESCRIPTOR  *Map;
  UINTN                            MapCount;
  INT32                            Root;
  INT32                            Node;
  INT32                            Reserved;
  INT32                            Length;
  CONST CHAR8                      *Type;
  UINT32                           AddressCells;
  UINT32                           SizeCells;
  RANGE                            Banks[MAX_RANGES];
  RANGE                            Holes[MAX_RANGES];
  RANGE                            Pieces[MAX_RANGES];
  UINTN                            BankCount;
  UINTN                            HoleCount;
  UINTN                            PieceCount;
  UINTN                            ReservedCount;
  RANGE                            ReservedRanges[MAX_RANGES];
  UINTN                            Index;
  UINTN                            Other;
  UINT64                           Added;
  UINT64                           Base;
  UINT64                           End;

  Root         = FdtPathOffset (Fdt, "/");
  AddressCells = GetCells (Fdt, Root, "#address-cells", 2);
  SizeCells    = GetCells (Fdt, Root, "#size-cells", 2);

  BankCount = 0;
  for (Node = FdtFirstSubnode (Fdt, Root); Node >= 0; Node = FdtNextSubnode (Fdt, Node)) {
    Type = FdtGetProp (Fdt, Node, "device_type", &Length);
    if ((Type != NULL) && (AsciiStrCmp (Type, "memory") == 0)) {
      BankCount = CollectReg (Fdt, Node, AddressCells, SizeCells, Banks, BankCount);
    }
  }

  ReservedCount = 0;
  Reserved      = FdtPathOffset (Fdt, "/reserved-memory");
  if (Reserved >= 0) {
    UINT32  ResAddress = GetCells (Fdt, Reserved, "#address-cells", AddressCells);
    UINT32  ResSize    = GetCells (Fdt, Reserved, "#size-cells", SizeCells);

    for (Node = FdtFirstSubnode (Fdt, Reserved); Node >= 0; Node = FdtNextSubnode (Fdt, Node)) {
      ReservedCount = CollectReg (Fdt, Node, ResAddress, ResSize, ReservedRanges, ReservedCount);
    }
  }

  if ((ReservedCount < MAX_RANGES) && GetInitrd (Fdt, &ReservedRanges[ReservedCount])) {
    ReservedCount++;
  }

  if (ReservedCount < MAX_RANGES) {
    ReservedRanges[ReservedCount].Base = (UINTN)Fdt;
    ReservedRanges[ReservedCount].End  = (UINTN)Fdt + FdtTotalSize (Fdt);
    ReservedCount++;
  }

  DEBUG ((DEBUG_ERROR, "ODINMEM: DT has %u memory ranges and %u reserved ranges\n", (UINT32)BankCount, (UINT32)ReservedCount));
  if (BankCount == 0) {
    return;
  }

  Status = gDS->GetMemorySpaceMap (&MapCount, &Map);
  if (EFI_ERROR (Status)) {
    return;
  }

  HoleCount = 0;
  for (Index = 0; Index < BankCount; Index++) {
    for (Other = 0; Other < MapCount; Other++) {
      if (Map[Other].GcdMemoryType != EfiGcdMemoryTypeNonExistent) {
        continue;
      }

      Base = MAX (Banks[Index].Base, Map[Other].BaseAddress);
      End  = MIN (Banks[Index].End, Map[Other].BaseAddress + Map[Other].Length);
      if ((Base < End) && (HoleCount < MAX_RANGES)) {
        Holes[HoleCount].Base = Base;
        Holes[HoleCount].End  = End;
        HoleCount++;
      }
    }
  }

  FreePool (Map);

  Added = 0;
  for (Index = 0; (Index < HoleCount) && (Added < ADD_LIMIT); Index++) {
    Pieces[0]  = Holes[Index];
    PieceCount = 1;
    for (Other = 0; Other < ReservedCount; Other++) {
      PieceCount = Subtract (Pieces, PieceCount, ReservedRanges[Other]);
    }

    for (Other = 0; (Other < PieceCount) && (Added < ADD_LIMIT); Other++) {
      Base = ALIGN_VALUE (Pieces[Other].Base, SIZE_2MB);
      End  = MIN (Pieces[Other].End, ADD_BELOW) & ~((UINT64)SIZE_2MB - 1);
      if ((End <= Base) || (End - Base < MIN_PIECE_SIZE)) {
        continue;
      }

      End = MIN (End, Base + (ADD_LIMIT - Added));

      Status = gDS->AddMemorySpace (
                      EfiGcdMemoryTypeSystemMemory,
                      Base,
                      End - Base,
                      EFI_MEMORY_UC | EFI_MEMORY_WC | EFI_MEMORY_WT | EFI_MEMORY_WB
                      );
      if (!EFI_ERROR (Status)) {
        Status = gDS->SetMemorySpaceAttributes (Base, End - Base, EFI_MEMORY_WB);
        if (EFI_ERROR (Status)) {
          gDS->RemoveMemorySpace (Base, End - Base);
        } else {
          Added += End - Base;
        }
      }

      DEBUG ((DEBUG_ERROR, "ODINMEM: system memory 0x%lx-0x%lx %r\n", Base, End - 1, Status));
    }
  }

  DEBUG ((DEBUG_ERROR, "ODINMEM: added 0x%lx bytes of system memory\n", Added));
}

STATIC
VOID
InitHsUsbPhy (
  VOID
  )
{
  CONST UINTN  PhyBase = 0x088E3000ULL;

  // Exact MIX 4 (SM8350 snps-femto-v2) HS PHY init from UsbConfigDxe (0xd32c..0xd460)
  MmioOr32 (PhyBase + 0x94, 0x2U);                  // CFG0: UTMI_PHY_CMN_CNTRL_OVERRIDE_EN = 1
  MmioOr32 (PhyBase + 0x50, 0x2U);                  // UTMI_CTRL5: POR = 1
  MmioOr32 (PhyBase + 0xB8, 0x1U);                  // REFCLK_CTRL: REFCLK_SEL = 1
  MmioAnd32 (PhyBase + 0x54, ~0x70U);               // HS_PHY_CTRL_COMMON0: FSEL = 0 (19.2MHz)
  MmioOr32 (PhyBase + 0x58, 0x20U);                 // HS_PHY_CTRL_COMMON1: PLLBTUNE = 1
  MmioAndThenOr32 (PhyBase + 0xA0, ~0x3U, 0x2U);    // REFCLK_SEL
  MmioOr32 (PhyBase + 0x58, 0x10U);                 // HS_PHY_CTRL_COMMON1: VBUSVLDEXTSEL0 = 1
  MmioOr32 (PhyBase + 0x60, 0x1U);                  // HS_PHY_CTRL1: VBUSVLDEXT0 = 1
  MmioAnd32 (PhyBase + 0xB4, ~0x1U);

  // MIX 4 odin-fdt.dts qcom,param-override-seq = <0x07 0x6c 0x0c 0x70 0x04 0x74>
  MmioWrite32 (PhyBase + 0x6C, 0x07U);
  MmioWrite32 (PhyBase + 0x70, 0x0CU);
  MmioWrite32 (PhyBase + 0x74, 0x04U);

  MmioOr32 (PhyBase + 0x5C, 0x1U);                  // HS_PHY_CTRL_COMMON2: VREGBYPASS = 1
  MmioAnd32 (PhyBase + 0x50, ~0x1U);                // UTMI_CTRL5: clear bit 0
  MmioAnd32 (PhyBase + 0x84, ~(0x10U | 0x40U));
  MmioAnd32 (PhyBase + 0x54, ~0x3U);
  MmioAnd32 (PhyBase + 0x80, ~0xFFU);
  MmioOr32 (PhyBase + 0x64, 0x8U);                  // HS_PHY_CTRL2: USB2_SUSPEND_N_SEL = 1
  MmioOr32 (PhyBase + 0x64, 0x4U);                  // HS_PHY_CTRL2: USB2_SUSPEND_N = 1
  MmioOr32 (PhyBase + 0x3C, 0x1U);                  // UTMI_CTRL0: SLEEPM = 1
  MmioAnd32 (PhyBase + 0x54, ~0x4U);                // HS_PHY_CTRL_COMMON0: SIDDQ = 0 (power on)
  MmioAnd32 (PhyBase + 0x50, ~0x2U);                // UTMI_CTRL5: POR = 0 (release reset)
  MmioAnd32 (PhyBase + 0x64, ~0x8U);                // HS_PHY_CTRL2: USB2_SUSPEND_N_SEL = 0
  MicroSecondDelay (20);
  MmioAnd32 (PhyBase + 0x94, ~0x2U);                // CFG0: UTMI_PHY_CMN_CNTRL_OVERRIDE_EN = 0
  MicroSecondDelay (20);
}

STATIC
VOID
InitUsbHostMode (
  VOID
  )
{
  CONST UINTN  UsbBase = 0x0A600000ULL;
  UINT32       Retries;

  // Stop Device controller if fastboot left DCTL.RUN_STOP set
  if ((MmioRead32 (UsbBase + 0xC704) & BIT31) != 0) {
    MmioAnd32 (UsbBase + 0xC704, ~((UINT32)BIT31));
    for (Retries = 0; Retries < 50; Retries++) {
      if ((MmioRead32 (UsbBase + 0xC70C) & BIT22) != 0) {
        break;
      }
      MicroSecondDelay (1000);
    }
  }

  // Re-initialize MIX 4 USB2 HS PHY (0x088E3000) out of fastboot suspend/retention
  InitHsUsbPhy ();

  // Clear Device-mode SW VBUS override in QSCRATCH_HS_PHY_CTRL
  MmioAnd32 (UsbBase + 0xF8810, ~((UINT32)(BIT20 | BIT28)));

  // USB2-only (no SS PHY on MIX 4): switch PIPE clock to UTMI clock (from UsbConfigDxe 0x8098)
  MmioOr32 (UsbBase + 0xF8808, 0x100U);   // PIPE_UTMI_CLK_DIS = 1
  MicroSecondDelay (100);
  MmioOr32 (UsbBase + 0xF8808, 0x1U);     // PIPE_UTMI_CLK_SEL = 1
  MmioOr32 (UsbBase + 0xF8808, 0x8U);     // PIPE3_PHYSTATUS_SW = 1
  MmioAnd32 (UsbBase + 0xF8808, ~0x200U); // PIPE3_SET_PHYSTATUS_SW = 0
  MicroSecondDelay (100);
  MmioAnd32 (UsbBase + 0xF8808, ~0x100U); // PIPE_UTMI_CLK_DIS = 0

  // Pulse DWC3 Core Soft Reset + PHY Soft Reset to cleanly exit Device mode
  MmioOr32 (UsbBase + 0xC110, BIT11);     // GCTL.CORESOFTRESET = 1
  MmioOr32 (UsbBase + 0xC200, BIT31);     // GUSB2PHYCFG.PHYSOFTRST = 1
  MmioOr32 (UsbBase + 0xC2C0, BIT31);     // GUSB3PIPECTL.PHYSOFTRST = 1
  MicroSecondDelay (50000);
  MmioAnd32 (UsbBase + 0xC200, ~((UINT32)BIT31));
  MmioAnd32 (UsbBase + 0xC2C0, ~((UINT32)BIT31));
  MicroSecondDelay (50000);
  MmioAnd32 (UsbBase + 0xC110, ~((UINT32)BIT11));
  MicroSecondDelay (1000);

  // Apply Qualcomm SM8350 SynopsysInitCommon + SynopsysInitHostConfig
  MmioOr32 (UsbBase + 0xF8828, 0x2);
  MmioAndThenOr32 (UsbBase + 0xC110, ~0x3000U, 0x1005U);
  MicroSecondDelay (1000);
  MmioAnd32 (UsbBase + 0xC200, ~(0x100U | BIT6)); // Clear ENBLSLPM & SUSPHY (dis_u2_susphy_quirk)
  MmioOr32 (UsbBase + 0xC2C0, 0x08000400U);
  MmioAndThenOr32 (UsbBase + 0xD010, ~0x00FF00FFU, 0x00060005U);
  MmioOr32 (UsbBase + 0xC10C, 0x04630000U);
  MmioOr32 (UsbBase + 0xC104, 0x00001E00U);
  MmioOr32 (UsbBase + 0xC60C, 0x00010000U);
  MmioAndThenOr32 (UsbBase + 0xC11C, ~0x00E00000U, 0x81600000U);
  MmioOr32 (UsbBase + 0x0420, 0x02000000U);
  MmioOr32 (UsbBase + 0x0430, 0x02000000U);
}

typedef
EFI_STATUS
(EFIAPI *QCOM_USB_PWR_CTRL_SET_VBUS_EN)(
  IN UINT8    PortIndex,
  IN BOOLEAN  bVbusEn
  );

STATIC EFI_GUID  mQcomUsbPwrCtrlProtocolGuid = {
  0xe07df17e, 0xe79e, 0x4150, { 0x93, 0x78, 0x50, 0x62, 0x3a, 0x14, 0x99, 0x4a }
};

STATIC BOOLEAN           mUsbReadyDone = FALSE;
STATIC EFI_SYSTEM_TABLE  *mSystemTable = NULL;

STATIC
VOID
ConPrintLine (
  IN CHAR16  *Line
  )
{
  if ((mSystemTable != NULL) && (mSystemTable->ConOut != NULL)) {
    mSystemTable->ConOut->OutputString (mSystemTable->ConOut, Line);
  }
}

STATIC
VOID
EFIAPI
OnReadyToBootUsb (
  IN EFI_EVENT  Event,
  IN VOID       *Context
  )
{
  CONST UINTN  UsbBase = 0x0A600000ULL;
  CONST UINTN  PhyBase = 0x088E3000ULL;
  UINT32       Sec;
  UINT32       Retries;
  VOID         *UsbPwrCtrl;
  EFI_STATUS   Status;
  CHAR16       Buf[160];

  if (mUsbReadyDone) {
    return;
  }
  mUsbReadyDone = TRUE;

  if ((mSystemTable != NULL) && (mSystemTable->ConOut != NULL)) {
    mSystemTable->ConOut->ClearScreen (mSystemTable->ConOut);
    mSystemTable->ConOut->SetAttribute (mSystemTable->ConOut, EFI_TEXT_ATTR (EFI_WHITE, EFI_BLACK));
  }

  InitUsbHostMode ();

  // Reset xHCI operational regs and enable Port Power (PP = BIT9) so CCS can be observed
  MmioOr32 (UsbBase + 0x0020, BIT1);
  for (Retries = 0; Retries < 100; Retries++) {
    if (((MmioRead32 (UsbBase + 0x0020) & BIT1) == 0) &&
        ((MmioRead32 (UsbBase + 0x0024) & BIT11) == 0))
    {
      break;
    }
    MicroSecondDelay (1000);
  }
  MmioOr32 (UsbBase + 0x0420, BIT9 | 0x02000000U);
  MmioOr32 (UsbBase + 0x0430, BIT9 | 0x02000000U);

  ConPrintLine (L"\r\n\r\n=== ODINUSB DIAG (15s) ===\r\n");
  ConPrintLine (L"Unplug Mac & plug USB hub+mouse NOW!\r\n\r\n");

  for (Sec = 0; Sec < 15; Sec++) {
    if (Sec == 4) {
      UsbPwrCtrl = NULL;
      Status = gBS->LocateProtocol (&mQcomUsbPwrCtrlProtocolGuid, NULL, &UsbPwrCtrl);
      if (!EFI_ERROR (Status) && (UsbPwrCtrl != NULL)) {
        QCOM_USB_PWR_CTRL_SET_VBUS_EN  SetVbusEn;
        SetVbusEn = *(QCOM_USB_PWR_CTRL_SET_VBUS_EN *)((UINT8 *)UsbPwrCtrl + 0x50);
        if (SetVbusEn != NULL) {
          Status = SetVbusEn (0, TRUE);
        }
      }
      UnicodeSPrint (Buf, sizeof (Buf), L"SetVbusEn(0,1) -> %r (ptr=%p)\r\n", Status, UsbPwrCtrl);
      ConPrintLine (Buf);
    }

    UnicodeSPrint (
      Buf,
      sizeof (Buf),
      L"t=%02u GCTL=%08x P1=%08x P2=%08x HSPC=%08x PHY54=%08x\r\n",
      Sec,
      MmioRead32 (UsbBase + 0xC110),
      MmioRead32 (UsbBase + 0x0420),
      MmioRead32 (UsbBase + 0x0430),
      MmioRead32 (UsbBase + 0xF8810),
      MmioRead32 (PhyBase + 0x54)
      );
    ConPrintLine (Buf);
    MicroSecondDelay (1000000);
  }
}

EFI_STATUS
EFIAPI
OdinBootMemoryDxeEntry (
  IN EFI_HANDLE        ImageHandle,
  IN EFI_SYSTEM_TABLE  *SystemTable
  )
{
  EFI_HOB_GUID_TYPE  *Hob;
  UINT64             Dtb;
  EFI_EVENT          ReadyToBootEvent;

  mSystemTable = SystemTable;

  gBS->CreateEventEx (
         EVT_NOTIFY_SIGNAL,
         TPL_CALLBACK,
         OnReadyToBootUsb,
         NULL,
         &gEfiEventReadyToBootGuid,
         &ReadyToBootEvent
         );

  Hob = GetFirstGuidHob (&gSiliciumEntryArgHobGuid);
  if (Hob == NULL) {
    DEBUG ((DEBUG_ERROR, "ODINMEM: no entry argument HOB\n"));
    return EFI_SUCCESS;
  }

  Dtb = *(UINT64 *)GET_GUID_HOB_DATA (Hob);
  if ((Dtb == 0) || ((Dtb & 3) != 0) || (FdtCheckHeader ((VOID *)(UINTN)Dtb) != 0)) {
    DEBUG ((DEBUG_ERROR, "ODINMEM: x0 0x%lx is not a device tree\n", Dtb));
    return EFI_SUCCESS;
  }

  DEBUG ((DEBUG_ERROR, "ODINMEM: device tree at 0x%lx, %u bytes\n", Dtb, (UINT32)FdtTotalSize ((VOID *)(UINTN)Dtb)));
  AddMemory ((VOID *)(UINTN)Dtb);
  return EFI_SUCCESS;
}
