# Operations log

| Step | Date | Action | Result |
| --- | --- | --- | --- |
| 1 | 2026-11-30 | Inspected existing `uefi-odin` repository, tags and working tree | HEAD `be458d2`; 11 old uncommitted files found |
| 2 | 2026-11-30 | Compared repository package with active Mu-Silicium `odinPkg` | Active tree was newer and contained touch/USB sources |
| 3 | 2026-11-30 | Backed up old uncommitted diff | `/tmp/muuefi-odin-old-uncommitted-20261130.patch`, 47,376 bytes |
| 4 | 2026-11-30 | Synced active package sources into the repository | Added `OdinTouchInitDxe` and `OdinUsbHostDxe`; updated DSC/FDF/APRIORI/DXE/libraries |
| 5 | 2026-11-30 | Audited active manifests | 74 APRIORI entries all appear in DXE; local INF sources resolve |
| 6 | 2026-11-30 | Neutralized project naming | Removed legacy project branding; diagnostic log renamed to `ODIN_UEFI.LOG` |
| 7 | 2026-11-30 | Corrected key-driver documentation | Removed wrong-board provenance and documented restart-reason writes |
| 8 | 2026-11-30 | Removed reference-unit identifier from DSDT source | Serial and CPU fingerprint replaced with generic reference-unit wording |
| 9 | 2026-11-30 | Rewrote repository documentation | README, porting notes, binary boundary and ACPI guide now match active sources |
| 10 | 2026-11-30 | Expanded publication ignores | Vendor binaries, firmware images, logs, keys and backups excluded |
| 11 | 2026-11-30 | Prepared GitHub rename | Target repository: `qine233/muuefi-odin`; history retained |
| 12 | 2026-11-30 | Recompiled DSDT | `iasl` succeeded; AML matched byte-for-byte, SHA-256 `362975bc8eabc2f91aad5df0be8c62e218e7c8e03912e91fbc7a2f935b383abc` |
| 13 | 2026-11-30 | Built DEBUG firmware from repository sources | EDK II build succeeded; 2,097,152-byte FD |
| 14 | 2026-11-30 | Packed DEBUG boot image | 1,867,776-byte Android boot image |
| 15 | 2026-11-30 | Corrected FD documentation | `0x9FC00000/0x100000` reservation plus `0x9FD00000/0x200000` FD |

## Validation record

| Check | Result |
| --- | --- |
| Source sync against active Mu package | Matched before documentation/comment neutralization |
| Secret and identifier scan | Passed; no legacy brand names, device identifiers, private keys or tokens found |
| Python syntax check | Passed for `DeviceBuild.py` and `mkbootimg.py` |
| DSDT reproducibility | Passed; compiled AML matches committed table |
| APRIORI/DXE cross-check | Passed; 74 APRIORI entries, none missing from DXE |
| EDK II DEBUG build | Passed; `- Done -` at 01:49:13 |
| Git diff check | Passed before staging |
| GitHub rename and push | Pending |

## Build artifacts

| Artifact | Size | SHA-256 |
| --- | --- | --- |
| `SILICIUM_UEFI.fd` | 2,097,152 bytes | `44143a4f05ad0c02a2afe3977e72ba23ec2efe8c949cd4bf3928d860b4fbcdaa` |
| `uefi-odin-woa-DEBUG.img` | 1,867,776 bytes | `72088da95648c2f603c7436612ae3acffaab5de51edf24108298864e67689221` |
