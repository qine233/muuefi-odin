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
| 16 | 2026-11-30 | Merged remote Windows ACPI work | Kept optional `USE_WINDOWS_ACPI` switch; removed legacy boot-component conflict branches |
| 17 | 2026-11-30 | Neutralized merged files and docs | Removed remaining old project names, device serial and local facts path |
| 18 | 2026-11-30 | Revalidated merged source | Brand/secret scan, Python AST, APRIORI/DXE and DSDT reproducibility passed |
| 19 | 2026-11-30 | Rebuilt both ACPI variants | Default and `USE_WINDOWS_ACPI=1` DEBUG builds passed; both FDs are 2 MiB |
| 20 | 2026-11-30 | Packed final DEBUG boot image | `muuefi-odin-v0.1.1-DEBUG.img` produced without device access |
| 21 | 2026-11-30 | Published merge release | `main` and `muuefi-odin-v0.1.1` pushed; remote repository verified |

## Validation record

| Check | Result |
| --- | --- |
| Source sync against active Mu package | Matched before documentation/comment neutralization |
| Secret and identifier scan | Passed; no legacy brand names, device identifiers, private keys or tokens found |
| Python syntax check | Passed for `DeviceBuild.py` and `mkbootimg.py` |
| DSDT reproducibility | Passed; compiled AML matches committed table |
| APRIORI/DXE cross-check | Passed; 74 APRIORI entries, none missing from DXE |
| EDK II DEBUG build | Passed; default and optional Windows ACPI variant |
| Windows ACPI runtime validation | Not performed; first-pass MTP DSDT still needs board deltas |
| Git diff check | Passed before staging |
| GitHub rename and push | Complete; `qine233/muuefi-odin` main and release tags verified |

## Build artifacts

| Artifact | Size | SHA-256 |
| --- | --- | --- |
| `SILICIUM_UEFI-merged-DEBUG.fd` | 2,097,152 bytes | `42041139a0df10517140ce2d92d1c2c32b0be02f82f52bf923c467b8b9175ce2` |
| `SILICIUM_UEFI-windows-acpi-DEBUG.fd` | 2,097,152 bytes | `39088a33da5d90194f1450684f3e3214077a7b60600f7fa9b743a3bdb4b24358` |
| `muuefi-odin-v0.1.1-DEBUG.img` | 1,499,136 bytes | `7d421a58d021713c50b602342f2626c85f55c78c998ebaca5292c6fff9a411ee` |
