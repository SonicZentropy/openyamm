# Deploying the fork build into an installed game

How the fork build gets into a Steam/GOG installation at
`Z:\Games\DungeonCrawlers\OpenYAMM` so that it starts from the launcher with **no
shortcut arguments**, keeps working across updates, and can be rolled back.

Validated end to end on 2026-11-28 against OpenYAMM 3.4 (MSYS2 UCRT64 build).

---

## 0. Why this is not a one-file copy

Three things have to line up, and each one fails in a way that looks like a
different bug:

| Piece | Without it |
|---|---|
| the executable | stock build, no fork behaviour |
| three MinGW runtime DLLs | `Entry Point Not Found: clock_gettime64` |
| `app/current` | loads the **dev tree** instead of the installed packs |
| `mods/` | Atlas button appears but there is no data behind it |

The stock install is MSVC-built and ships **no DLLs at all**, so a MinGW build
has to bring its own runtime. The installation also self-identifies through
`app/current`, without which it silently falls back to a path compiled into the
binary. Neither is obvious from the code.

---

## 1. Executable

Keep a rollback before overwriting anything:

```nushell
Copy-Item Z:\Games\DungeonCrawlers\OpenYAMM\app\3.4\openyamm.exe `
          Z:\Games\DungeonCrawlers\OpenYAMM\app\3.4\openyamm.exe.stock-backup

Copy-Item Z:\workspace\AI\openyamm\build-atlas\game\oy_run.exe `
          Z:\Games\DungeonCrawlers\OpenYAMM\app\3.4\openyamm.exe -Force
```

`oy_run.exe` is the stripped twin of the 3 GB symbol build. Windows refuses a PE
over 2 GB, so `openyamm.exe` in `build-atlas/game` can never be the one deployed.

Rollback:

```nushell
Copy-Item Z:\Games\DungeonCrawlers\OpenYAMM\app\3.4\openyamm.exe.stock-backup `
          Z:\Games\DungeonCrawlers\OpenYAMM\app\3.4\openyamm.exe -Force
```

A Steam update replaces `openyamm.exe`. Keep `build-atlas\game\oy_run.exe` around
and re-copy it afterwards; `mods/` is untouched by updates.

## 2. The three MinGW runtime DLLs

The deployed exe has exactly three non-system imports. Derive them, never assume:

```bash
objdump -p app/3.4/openyamm.exe | grep "DLL Name"
```

```
libgcc_s_seh-1.dll
libstdc++-6.dll
libwinpthread-1.dll
```

Copy them from the same MSYS2 environment the build used:

```nushell
$dst = "Z:\Games\DungeonCrawlers\OpenYAMM\app\3.4"
foreach ($d in "libgcc_s_seh-1.dll", "libstdc++-6.dll", "libwinpthread-1.dll") {
    Copy-Item "C:\msys64\ucrt64\bin\$d" "$dst\$d" -Force
}
```

### The failure this prevents

```
openyamm.exe - Entry Point Not Found
The procedure entry point clock_gettime64 could not be located in
the dynamic link library ...
```

`clock_gettime64` is a **UCRT32** export. `C:\Windows\System32\ucrtbase.dll` does
not define it — UCRT is the `api-ms-win-crt-*` split — and neither does a
*mingsvcrt* build of `libstdc++`/`libwinpthread`. It is provided by MSYS2's ucrt
builds of those two libraries.

Because the game shipped with no DLLs, Windows searched PATH, found an MSYS2 the
user already had, and loaded a mismatched pair. Shipping the three beside the exe
puts the application directory first in the search order, so nothing on PATH can
substitute them.

**Do not "fix" this by adding MSYS2 to PATH.** That exposes 1000+ unrelated DLLs
and ABI variants to the game and trades a clear failure for a confusing one.

## 3. `app/current`

`isReleaseInstallation()` (`engine/UserDataPaths.cpp:50`) is satisfied by either
`<install>/assets/index.json` or `<install>/app/current`. In 3.4 only the second
applies, and it is a plain **text file containing the version**:

```nushell
Set-Content Z:\Games\DungeonCrawlers\OpenYAMM\app\current "3.4"
```

Without it `AppInstallation::containing()` returns `nullopt`, and `main.cpp`
falls through to `AssetPaths::getDevelopmentAssetRoot()` — the
`OPENYAMM_DEV_ASSETS_DIR` string compiled into the binary.

Symptom, in the startup banner:

```
Development assets: Z:/workspace/AI/openyamm/assets_dev          <- wrong
Development assets: Z:\Steam\steamapps\common\DungeonCrawlers\OpenYAMM\app\3.4  <- right
```

Everything appears to work while the dev tree is present, and breaks the day it
moves. Check this line first whenever the game behaves as though content is
missing or stale.

## 4. Data the packs do not ship: `mods/`

`mountMods()` (`engine/AssetFileSystem.cpp:1168`) runs unconditionally in the
packaged branch, next to the language and named-mod mounts:

```cpp
if (!mountLanguagePack(true) || !mountNamedMods(true) || !mountMods(m_installedContentOptions.modsRoot))
```

Each folder mirrors a package root: `mods/engine/x` replaces `engine/x`,
`mods/worlds/<id>/y` replaces `worlds/<id>/y`. There is **no `mod.yml`, no enable
list and no flag** — this is the loose-file mod support, not the named-mod system.
It lives outside `app/3.4`, so an update cannot touch it.

`modsRoot` is `current_path() / "mods"` (`main.cpp:488`), i.e. the install root
when started the normal way. Starting the exe from `app\3.4` directly looks for
`app\3.4\mods` and finds nothing.

### Copy only what is missing

For the Atlas that is the presentation, one data table, the per-map event
sidecars and one generated icon:

```
mods/engine/world/atlas/{mm6,mm7,mm8}.yml
mods/engine/data_tables/quest_locations.txt
mods/worlds/{mm6,mm7,mm8}/events/maps/*_00_*.lua
mods/worlds/mm8/icons_x2/eleme.bmp
```

639 files, 0.7 MB.

Do **not** copy all of `assets_dev`. It also mirrors packed game data with
dev-tree copies and would shadow real content with development versions.

## 5. Verifying

Launch normally and read the banner and the mod report:

```
Development assets: Z:\Steam\steamapps\common\DungeonCrawlers\OpenYAMM\app\3.4
Mods: 639 files from Z:/Steam/steamapps/common/DungeonCrawlers/OpenYAMM/mods
```

No `could not resolve texture`, `unusable`, or entry-point dialog.

To prove the DLLs are self-contained, run with MSYS2 removed from the
environment — a desktop launch has none of it:

```bash
cd /z/Games/DungeonCrawlers/OpenYAMM
env -u MSYSTEM -u CHERE_INVOKING PATH="/c/Windows/system32:/c/Windows" \
    ./app/3.4/openyamm.exe --world mm8
```

`--help` returning 0 is enough to prove the loader is satisfied; the banner and
`Mods:` line prove the content roots.

## 6. `mods/` is invisible to headless diagnostics

Every `headless-*` command builds its own `AssetFileSystem` and calls
`initialize(...)` **without** `installedContentOptions`
(e.g. `HeadlessOutdoorDiagnostics.cpp:4388`), so `modsRoot` is empty and
`mountMods` returns early. Only the real application path passes them:

```cpp
// engine/EngineApplication.cpp:937
assetFileSystem.initialize(basePath, m_config.assetRoot, ...,
                           m_config.activeWorldId, m_config.installedContent);
```

A headless run therefore says nothing about `mods/`. Verify with a windowed
launch and grep the log.

---

## Checklist

```
[ ] copy oy_run.exe over app/3.4/openyamm.exe   (stock kept as .stock-backup)
[ ] copy libgcc_s_seh-1, libstdc++-6, libwinpthread-1 from C:\msys64\ucrt64\bin
[ ] write "3.4" into app/current
[ ] stage mods/ with the atlas ymls, quest_locations.txt, *_00_*.lua and eleme.bmp
[ ] launch from the install root and confirm the Development assets and Mods lines
```
