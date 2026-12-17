# sadcat script buffer

**By sadcat** · Copyright (c) 2026 sadcat · [PolyForm Noncommercial 1.0.0](LICENSE)

Raises the DayZ **server's** script memory limit. Each script module (Game,
World, Mission) gets a fixed 32 MiB buffer that's hard-coded in the engine. Big
modded servers hit it: the server crashes in `memmove`, or the log says
`Out of static buffer memory`. This lets a **community or private server** give
its own modules more room, for example 64 MiB.

> **For community and private servers only.** It turns itself on only when the
> server runs `-serverMod` mods. Official and public-hive servers can't run mods,
> and Bohemia's hosting rules ban third-party tools on them.

## What it does

`hid.dll` sits next to `DayZServer_x64.exe`. Windows loads it before the server
starts. It finds the engine's script loader and raises the Game, World and
Mission buffer sizes in memory, then passes every normal `hid.dll` call through
to the real Windows `hid.dll`.

- **Server only.** It never runs in the client, and players need nothing.
  Clients keep their 32 MiB, so it only helps with **server-side** script:
  `-serverMod` mods and code inside `#ifdef SERVER`. Code that clients load with
  `-mod` must still fit in 32 MiB on their side.
- **Opt-in.** It does nothing unless the launch line has `-scriptBufferMB=<33..256>`
  **and** a non-empty `-serverMod=`.
- **Survives normal DayZ updates.** It doesn't use fixed addresses. It searches
  for the loader code by its shape, so it still finds it when an update moves it.
  The same DLL works on 1.30 stable, experimental and diag, where that code sits
  at a different address in each build.
- **Fails safe.** In the rare case an update changes the loader code itself, it
  patches nothing and writes `FAILED` to its log, so the server runs as vanilla
  with 32 MiB. It never patches bytes it doesn't recognise.
- **Changes no files.** The game exe on disk stays untouched, and there's no
  network access and no telemetry.

Tested on DayZ **1.30** stable and experimental, Windows servers.

## Install

1. Download `hid.dll` from the release, or build it yourself (below).
2. Put it in the server root, next to `DayZServer_x64.exe`.
3. Add `-scriptBufferMB=64` to the server's launch parameters. It needs your
   usual `-serverMod=...`.
4. Start the server and check:
   - `sadcat_scriptbuffer.log` next to the exe says `PATCHED`.
   - The server's script log (`script_*.log` in your profiles folder) shows
     `Module: World; ... used X/67108 kB`. 67108 means 64 MiB; vanilla is 33554.

64 is plenty for most servers. Each MiB is reserved three times (Game, World,
Mission), so 64 uses about 100 MB more RAM than vanilla.

**Uninstall:** delete `hid.dll`, or remove `-scriptBufferMB`.

### CFTools Architect

Architect runs on your own machine, so the server root is yours. To put the DLL
back before every start, use the example pre-start hook
`lifecycle.pre-start.bat`: set its `SBP_DLL` path and place it in Architect's
`lifecycle_hooks` folder. You still need `-scriptBufferMB` and `-serverMod` on
the launch line. Not yet tested on an Architect-managed server.

### Rented game servers

This only works where you can upload a `.dll` into the server root. Many hosts
don't allow that.

### Conflicts

Only one `hid.dll` can sit in the server root. This doesn't work alongside
another `hid.dll` loader, such as InfinityDayZ.

## The log

`sadcat_scriptbuffer.log` is rewritten on every server start, for example:

```
2026-12-17 14:24:06 sadcat_scriptbuffer 1.0.0 by sadcat: PATCHED: Game/World/Mission static buffers 0x2000000 -> 0x4000000 (64 MiB) at RVA ...
```

| Says | Meaning |
|---|---|
| `PATCHED` | Working. |
| `inactive: no -scriptBufferMB` | Not asked for; vanilla 32 MiB. |
| `inactive: no -serverMod= mods` | Not a modded server; vanilla 32 MiB. |
| `inactive: ... outside 33..256` | Bad value; vanilla 32 MiB. |
| `FAILED: signature matched N loader groups` | Rare: this DayZ build changed the engine's script loader, so it stays vanilla with 32 MiB. Check for a newer sadcat_scriptbuffer release. |

After a DayZ update, check the log once. `PATCHED` means nothing needs doing.

## Build it yourself

Needs Windows, Python 3 and Visual Studio 2019+ (or Build Tools) with the C++
workload.

```
python build.py --test
```

This writes `build/hid.dll`. `--test` maps every DayZ exe in your Steam libraries
as an image (nothing runs) and checks that the patch finds and writes all three
sizes.

| File | What |
|---|---|
| `patch.h` | Finds the loader and patches the sizes |
| `dllmain.cpp` | The proxy DLL and its safety checks |
| `version.h`, `hid.rc` | Name, version and author shown in the DLL's Properties |
| `test_patch.cpp` | Offline test |
| `build.py` | Build and test |
| `lifecycle.pre-start.bat` | CFTools Architect hook example |

## License and credit

sadcat script buffer is made by **sadcat** and licensed under the
[PolyForm Noncommercial License 1.0.0](LICENSE). You may use, change and share
it for noncommercial purposes. Keep the `Required Notice: Copyright (c) 2026
sadcat` line and credit sadcat in anything you share. Selling it or bundling it
into a paid product is not allowed.

The author, version and copyright are also built into `hid.dll`.

Not affiliated with or endorsed by Bohemia Interactive. DayZ is a trademark of
Bohemia Interactive a.s. Use at your own risk.
