# WMI objects can be used from another thread

AI-assisted (Claude), original code, LGPL-2.1-or-later. **Candidate only**: `patches/series` is unchanged. Written on 2026-12-30 against Wine 11.23.

## Problem

SOLIDWORKS Visualize 2026 says "Your system does not meet the minimum hard drive disk space requirements" with 295 GiB free, and ends. In its trace, five times:

```
warn:ole:CoGetPSClsid No PSFactoryBuffer object is registered for IID {9556dc99-828c-11cf-a37e-00aa003240c7}
warn:ole:marshal_object couldn't get IPSFactory buffer for interface {9556dc99-828c-11cf-a37e-00aa003240c7}
.NET error 80004002
```

That is `IWbemServices`: Visualize cannot use WMI from a second thread. **Whether the message about the disk comes from this is not known.** It also asks
`GetDiskFreeSpaceEx` for C: and D:, and that gives the right numbers in tests of our own.

## The patch

- Proxies for the interfaces of `wbemcli.idl` that are not local, registered by `wbemprox.dll`. An existing prefix gets them when Wine updates it.
- The free threaded marshaler for the services, the enumerator and the objects.
- Tests in `services.c`.

## Results

2026-12-30, in a container, winum-11.23-2 against a copy with only `wbemprox.dll` replaced, a new prefix for each.

| Check | winum-11.23-2 | with the patch |
| --- | --- | --- |
| Both architectures build, the patch applies without fuzz | - | yes |
| `wbemprox:services`, x86_64 and i386 | 5 failures, all new checks | **0 of 91** |
| `wbemprox:query` | 2 failures | the same 2 |
| `wbemprox:timezone`, `wbemdisp:wbemdisp` | 0 failures | 0 failures |
| `dxdiagn:container` | 7 failures | the same 7 |
| [Reproducer](../../../docs/wine-repro/wbemprox-marshal/README.md) with real .NET 4.8, x86_64 | 7 of 24 fail | **0** |

## Open

- Measure on Windows: the new test and the reproducer.
- `IWbemContext` has no marshaler, so a call through a proxy with a context fails. .NET gives none unless the program sets one.
- The CLSID of the proxies is the IID of the first interface, as in other libraries of Wine. The one of Windows was not looked up.
- Cross review by a second assistant, L0 in CI, L4 in Visualize.
