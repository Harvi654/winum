# WMI objects made in one thread and used in another

`cross.cs` (original, .NET Framework 4.8, nothing of a vendor) makes WMI objects with `System.Management` in one thread and uses them in another,
for every pair of apartment kinds. It only reads, prints no names, and needs no rights.

```
C:\Windows\Microsoft.NET\Framework64\v4.0.30319\csc.exe /platform:x64 /r:System.Management.dll cross.cs
cross.exe
```

2026-12-30, real .NET 4.8 in a container, 24 checks:

| Build | ok | FAIL |
| --- | --- | --- |
| winum-11.23-2 | 17 | 7: once `STA -> MTA collection`, and all of `STA -> STA`; `InvalidCastException` 80004002, the later ones 80004003 because nothing was made |
| with only the free threaded marshaler | 17 | 7, the same: .NET calls `CoGetStandardMarshal()` and never asks the object for `IMarshal` |
| with the [candidate](../../../patches/candidates/wbemprox-marshal-interfaces/README.md) | **24** | 0 |

Windows: not measured yet.
