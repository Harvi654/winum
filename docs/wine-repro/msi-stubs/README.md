# What the unfinished functions of msi.dll do on Windows

Measured for `patches/candidates/msi-stubs/`, starting from a static audit of `msi.dll` in winum-11.23-2 (2026-12-29): 73 of 296 exports are
stubs, return a fixed error or report success without doing anything. Original programs, AI-assisted (Claude), LGPL-2.1-or-later. They only use
packages and databases that they make themselves.

| File | What it is |
| --- | --- |
| `measure.c`, `measure2.c` to `measure5.c` | print what each function returns, without a judgement |
| `windows-11.txt`, `-2` to `-5` | the output on Windows 11, online clone, 10.0.26300.10251, 64 bits; 32 bits gave the same |
| `winum-11.23-2.txt`, `-2`, `-3` | the output of winum-11.23-2. Calls that crash it or do not exist there are left out |
| `patched.txt`, `-2` to `-5` | winum-11.23-2 with the candidates, all calls; 32 bits gave the same. There is no "before" for 4 and 5: six of 14 and all four parts end with a crash or never come back |
| `measure6.c` to `measure8.c`, `windows-11-6.txt` to `-8`, `patched-6.txt` to `-8` | the questions of the review: level of the user interface, last source, concurrent uses; volumes and large costs; what is left after a failed change |
| `measure9.c`, `windows-11-9.txt`, `patched-9.txt` | a full drive with two equal volumes, one gets space and the other needs it |
| `disks.cmd`, `equal.cmd`, `disk.cmd`; `check-disks.cmd` | make the volumes for `measure7.c volumes` and `measure9.c` on Windows; check that they leave alone what is not theirs |
| `folders.c`, `folders.sh`, `patched-folders.txt` | volumes behind the folders of a drive that is too small, for Wine only |
| `disks.sh`, `volumes.sh`; `check-volumes.sh` | the same volumes for Wine; check that the scripts leave a prefix alone |
| `windows-10-6.txt` to `-9`, `windows-10-l1.txt`, `windows-10-l1-2.txt` | the output on offline Windows 10, 10.0.19045.6466, 64 bits (the last two also 32) |
| `components.c` | components of several users, for Wine only |
| `level.c` | whether asking for the level changes it |
| `review-2026-12-29.md`, `review-2026-12-29-2.md` | **the answers to every point of both reviews** |
| `l1.c`, `test-body.h` | the Wine tests of the candidates as a program for Windows |
| `make-test-body.py` | makes `test-body.h` from the patched Wine source; run it again when a test changes |

## How to repeat it

```sh
x86_64-w64-mingw32-gcc -O2 -s -static -o measure-x86_64.exe measure.c -lmsi
x86_64-w64-mingw32-gcc -O2 -s -static -o l1-x86_64.exe l1.c -lmsi
i686-w64-mingw32-gcc -O2 -s -static -o l1-x86.exe l1.c -lmsi
```

Run them as administrator in a VM, each in an empty folder: they install two small packages and remove them again. In Wine, set
`MSI_STUBS_ALL=1` for the measure programs when the candidates are in the build. `measure5.c` also needs `-lole32`.

| `l1.c` | Result |
| --- | --- |
| Windows 11, online clone, 10.0.26300.10251, 2026-12-29, compiled there with Zig 0.17.1 | **4458 checks, 0 failures**, 64 and 32 bits |
| winum-11.23-2 with the candidates | 4440 checks, 0 failures, 64 and 32 bits (the number depends on the free space) |
| winum-11.23-2 | crashes in the first test, after 12 failures |
| Windows 10, offline (L1), 10.0.19045.6466, 2026-12-29, the state before the review | 3400 checks, 3 failures, 64 and 32 bits: the last error is kept for the process, and a database opened as a patch leaves the error 2219. The tests accept both now |
| the same, the state after the first review (`53d8f1d`) | **4430 checks, 0 failures**, 64 and 32 bits. The check of two threads has been made strict since |
| the same, the state after the second review (`26ab2ca`) | **4438 checks, 0 failures**, 64 and 32 bits; both controls fail as they have to |

Windows corrected the tests three times: it does not accept a product that is only a key in the registry (two runs), and it remembers where an
enumeration of clients is. In the second part it corrected four: `MsiViewModify` looks at the mode before the handles, `INSTALLSTATE_DEFAULT` of a
component is the requested state, a database that is opened as a patch leaves no error record, and importing an empty file or one without lines
can crash Windows itself (0xc0000005, 0xc0000374), so these two are not in the tests although `windows-11-4.txt` has a result for them.

## The audit's list

| Exports | State |
| --- | --- |
| `MsiGetFeatureUsage`, `MsiGetFeatureValidStates`, `MsiVerifyDiskSpace`, `MsiIsProductElevated`, `MsiEnumClientsEx`, `MsiSourceListClearSource`, `-ClearAll`, `-ClearAllEx`, `-ClearMediaDisk`, `-ForceResolution`, `-ForceResolutionEx` (21 with A and W) | **candidate** |
| `MsiGetLastErrorRecord` | **candidate** |
| `MsiBeginTransaction`, `MsiJoinTransaction`, `MsiEndTransaction` | open |
| `MsiRemovePatches`, `MsiGetPatchFileList`, `MsiExtractPatchXMLData` | open |
| `MsiDatabaseGenerateTransform`, `MsiCreateTransformSummaryInfo` | open |
| `MsiAdvertiseProduct(Ex)`, `MsiAdvertiseScript`, `MsiProcessAdvertiseScript`, `MsiGetProductInfoFromScript` | open |
| `MsiProvideComponentFromDescriptor`, `MsiConfigureFeatureFromDescriptor`, `MsiReinstallFeatureFromDescriptor`, `MsiQueryFeatureStateFromDescriptor`, `MsiProvideAssembly` | open |
| `MsiInstallMissingComponent`, `MsiInstallMissingFile`, `MsiPreviewBillboard`, `MsiGetProductCodeFromPackageCode` | open |
| `MsiInvalidateFeatureCache`, `MsiNotifySidChange`, `MsiDeleteUserData`, `Migrate10CachedPackages`, `MsiSetOfflineContext`, `QueryInstanceCount` | open |

Of the conditional limits, `MsiProvideComponent`, `MsiUseFeature` and the comparison of different types in a query are candidates too. Open are the
actions `IsolateComponents`, `RMCCPSearch`, `RegisterComPlus`, `UnregisterComPlus`, `InstallSFPCatalogFile`, the rest of `MigrateFeatureStates`
and the empty results of the COM automation.

## Faults that were not in the audit

- `MsiViewExecute` crashes when a query has a `?` and gets no record.
- A null in a number column is smaller than every number, so `<` finds it.
- `MsiSourceListAddSourceEx` mixes up a list of more than two sources, adds a source twice, and stores a wrong index for the last used one.
- `MsiSourceListEnumMediaDisks` returns the values `DiskPrompt` and `MediaPackage` as disks.
- `MsiProvideComponent` fails with the usual mode even when everything is installed.
- `MsiEnumClients` leaves out the products of the machine when the user has components.
- `MsiConfigureFeature` uses memory that was not initialized for a product of the machine.
- `MsiDatabaseExport` crashes without a table, `MsiDatabaseMerge` without a table for the conflicts, `MsiGetFeatureCost` for the parents of a feature.
- A query that ends with a minus never comes back.
- An `INSERT` with a value that does not fit leaves half a row in the table.
- `MsiGetFeatureCost` returns 0 unless the state is the requested one, and a file near 2 GB has a negative cost.
- An installation that the disk is too small for starts and fails in the middle.
- A product is unregistered when adding a feature to it fails, a removed feature counts as advertised, and `MsiConfigureFeature` changes the level of the
  user interface for the whole process.
- `MsiEnumComponentsEx` leaves out components of the last user.
- A custom action of type 19 cannot find its message in the table `Error`.

## What still differs from Windows with the candidates

**On purpose:** Windows remembers for each thread where an enumeration of clients is. It returns 87 once when another one starts early, and for an
index out of order. The candidate only looks at the arguments. A program that counts up from 0 sees no difference.
Windows does not notice that a disk is too small when the costs do not fit in an int, and looks only at the root of a drive when a larger volume is behind
the folder. The properties of the primary volume are set in `CostFinalize` already.

**Left open**, each visible in the two outputs:

- Queries: a table twice in `FROM` (2230) and a column that is in two tables (2235) are errors on Windows. `ALTER TABLE T` alone and a comparison
  with a lone minus are not.
- Views: Windows refuses a fetch before the first execute and `MSIMODIFY_REFRESH` with another key; `MSIMODIFY_VALIDATE_NEW` needs `_Validation` (2205).
- The error record in a custom action: its handles belong to another process, so nothing is recorded there.
- The summary of a storage that is not a database can be read on Windows, 1627 in Wine. Property 99 of a summary returns 1629, not 1608.
- Costs: Windows adds about 100 KB for the installer itself. It looks at the files only in `InstallValidate`, so the costs before that are 1626 there.
  A second `CostInitialize` returns 1603, a drive that does not exist makes `CostFinalize` fail.
- After "cancel" to the message about the disk, Windows asks once more (1602). It can also offer to go on without rollback.
- `S > ?` with a string column can be opened on Windows. A fetch after `UPDATE` returns a row in Wine.
- A feature without a parent that has the attribute to follow its parent makes `CostFinalize` fail on Windows.
- The action states of child features after `MsiSetFeatureState`.
- The order of media disks, and empty `DiskPrompt` and `MediaPackage` values that stay.
- Asking for the level of the user interface drops its flags on Windows.

**Not measured:** managed products of a user, products of other users, source lists of patches, and a feature whose registry key (not file) is missing.
