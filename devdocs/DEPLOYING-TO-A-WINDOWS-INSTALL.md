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

## 4. Data the packs do not ship: a named mod

The Atlas data is not in the packs, so it ships as a **named mod**: a folder in
`<install>/mods/` with a manifest and an entry in `mods/enabled.yml`. A named mod
is switchable, is listed by the `mods` console command, and — unlike a bare folder
— is a declared unit rather than anonymous loose files.

```
mods/
  enabled.yml                  format: 1 / enabled: [interactive_atlas]
  interactive_atlas/
    mod.yml                    format 1, id must equal the folder name
    engine/...                 files as the engine package holds them
    worlds/<world>/...         files as a world package holds them
```

`engine/` and `worlds/` inside the mod mirror the package roots, so no path is
rewritten: `mods/interactive_atlas/engine/world/atlas/mm8.yml` replaces
`engine/world/atlas/mm8.yml`, and `worlds/mm6/events/maps/*.lua` replace theirs.

The Atlas mod carries 640 files (~0.7 MB): the three presentation tables, the
per-map event sidecars that give a map's events their sites, rewards and NPC
topics, `engine/data_tables/quest_locations.txt`, and the generated MM8 Plane of
Earth icon.

### `engine/scripts/common/event_support.lua` — the one engine file it must carry

The per-map sidecars (`*_00_autonote_refs.lua` and friends) call the Atlas
registration API by bare name — `SetMapAutonoteRefs`, `SetMapSiteReference`,
`SetGlobalQBitGrants` and fourteen more. Those names are defined in
`scripts/common/event_support.lua`, which is an **engine** file and therefore
comes from `engine.core-*.zip`.

Upstream 3.5's packed copy does **not** define them. On 3.5 an install carrying
only the data files dies like this:

```
Failed to load local event Lua: events/maps/oute3.lua + ... + oute3_shrine.lua:
  3126: attempt to call a nil value (global 'SetMapAutonoteRefs')
GameApplication: loadCurrentSessionMap failed to load map assets for oute3.odm
```

A dev build hides this, because `assets_dev/engine/scripts/common/event_support.lua`
supplies the block through the overlay. A packaged install has no overlay, so the
pack's copy wins, the call is undefined, and **one** undefined call fails the whole
chunk — every map on the world, not just the annotated one.

The fix is to ship the block, not the whole file. Appending only:

- keeps 3.5's newer content, including its `CyberneticsSkill` / `Cybernetics` names
  at `0x0144`, which the dev tree still calls `ImplantsSkill` / `Implants`. Copying
  the dev file wholesale would silently revert that upstream rename.
- adds 179 lines; the rest of the file already matches the pack.

The block needs `ensureMetaScope` (16 uses) and `function support.` (148), both
already present in 3.5, so it is additive and self-consistent.

```bash
python - <<'PY'
import zipfile, glob, os
pack = glob.glob(r"Z:/Games/DungeonCrawlers/OpenYAMM/assets/packs/engine.core-*.zip")[0]
with zipfile.ZipFile(pack) as z:
    p = z.read("scripts/common/event_support.lua")
dev = open("assets_dev/engine/scripts/common/event_support.lua","rb").read()
block = dev[dev.find(b"-- The Atlas's registration API."):]
os.makedirs("mods/interactive_atlas/engine/scripts/common", exist_ok=True)
open("mods/interactive_atlas/engine/scripts/common/event_support.lua","wb").write(p + block)
PY
```

Verify by relaunching and checking the log: `attempt to call a nil value` and
`failed to load map assets` must both be **0**. Each future upstream release that
adds registration names needs this file regenerated the same way.

### `engine/ui/gameplay/journal.yml` — the button lives here

Same failure mode, one layer up. `JournalAtlasButton` is not drawn in C++; it is
a **yml node**, and the pack's `journal.yml` does not have it. Without a shadow the
Atlas data loads, the console reports the mod, and no button appears anywhere.

The pack's copy and `assets_dev`'s differ by exactly one insertion — 31 lines at
packed line 496, before `JournalMapZoomInButton` — so the merge is additive:

```bash
python - <<'PY'
import zipfile, glob, os
pack = glob.glob(r"Z:/Games/DungeonCrawlers/OpenYAMM/assets/packs/engine.core-*.zip")[0]
with zipfile.ZipFile(pack) as z:
    packed = z.read("ui/gameplay/journal.yml").decode("utf-8","replace")
dev = open("assets_dev/engine/ui/gameplay/journal.yml", encoding="utf-8", newline="").read()
a = packed.splitlines(keepends=True)
b = dev.replace("\r\n", "\n").splitlines(keepends=True)   # pack is LF, dev is CRLF
merged = "".join(a[:495]) + "".join(b[495:526]) + "".join(a[495:])
os.makedirs("mods/interactive_atlas/engine/ui/gameplay", exist_ok=True)
open("mods/interactive_atlas/engine/ui/gameplay/journal.yml","w",encoding="utf-8",newline="").write(merged)
PY
```

Two traps in that snippet, both hit for real:

- **Line endings differ.** The pack is LF, `assets_dev` is CRLF. Normalise `dev` to
  the pack's convention; writing the dev file's CRLF into a LF package adds a byte
  per line. Match the file being shadowed, not the working copy.
- **The block includes its trailing blank separators.** Slicing 30 lines drops a
  blank and leaves two packed `- id:` siblings fused; it is 31 lines. Assert
  `block[0]` is the button and `block[-1]`/`block[-2]` are blank before writing.

Validate before launching — a malformed yml is worse than a missing button:

```bash
python -c "import yaml; yaml.safe_load(open('mods/interactive_atlas/engine/ui/gameplay/journal.yml',encoding='utf-8'))"
```

Then confirm the engine took it: the log must contain
`journal.yml replaces the game's file`.

### The general rule for any fork UI or event feature

A fork feature that ships data into an install needs **every layer the packs own**,
not just the new files. For the Atlas that is three: the registrations
(`event_support.lua`), the widget tree (`journal.yml`), and the data
(`engine/world/atlas/*.yml`, `worlds/**`). Adding a fourth kind of asset means
asking which packed file describes it and shadowing that too.

The dev build cannot tell you: its overlay supplies the engine layers silently, so
a missing shadow only shows up against a real install on the current upstream
release.

`mountNamedMods()` (`engine/AssetFileSystem.cpp`) reads the catalog and mounts
what `enabled.yml` lists, in order. **A mod the list does not name is off** — an
installed folder changes nothing by itself, which is the safer default. Refusals
are logged with a reason and shown by the `mods` console command.

The folder lives outside `app/<version>`, so an update cannot touch it.

### Watch the working directory

`modsRoot` is `current_path() / "mods"` (`game/app/main.cpp:488`), and
`enterUserDataDirectory()` **`current_path(root)`** when `--user-data` is given
(`main.cpp:345`). So:

- a normal launch from the install folder reads `<install>/mods` ✓
- a launch with `--user-data <dir>` reads `<dir>/mods`, **not** the install's

That second case is the trap. Testing an installed named mod with `--user-data`
looks in the wrong place and reports nothing at all, which reads as "the mod is
broken" when it is simply not being looked for.

### Checking it mounted

Run from the install root with no `--user-data`, and look for:

```
Mods: interactive_atlas 1.0 is on (Interactive Atlas)
Mods: interactive_atlas: engine/world/atlas/mm8.yml is a new file
```

"is a new file" is expected for every Atlas file — the packs carry none of them.
Only the first ~200 are logged; a later `Mods: and N more files` line gives the
rest. In game, `mods` (after `console=true` in `settings.ini`) lists it.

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

## Which artefact to copy, and keeping it current

The build produces a single runnable binary:

| File | Size | Use |
|---|---|---|
| `build-atlas/game/oy_run.exe` | ~50 MB stripped | **the one to run and to copy into an install** |

The build keeps symbols out of the binary and in `openyamm.dbg`, so no PE ever exceeds
2 GB — Windows refuses to load a PE over 2 GB, which is why an unstripped `openyamm.exe`
cannot be run (and why it is not kept around).

`build/` is a different, stale tree — an engine-only build from before the Atlas
work. Deploy from `build-atlas/` only.

Run `build-atlas.cmd` from the repo root instead of driving cmake by hand. It builds,
then always writes `openyamm.dbg` and refreshes `oy_run.exe`, and refuses to report
success if either step failed:

```
build-atlas.cmd          incremental
build-atlas.cmd clean    full rebuild
```

`build-atlas.cmd` deletes `build-atlas/game/openyamm.exe` after the debug split, so a
3 GB executable never sits in the tree where a tool can try to launch it. Same for the
unit-test binary: run `build-atlas/tests/openyamm_unit_tests_stripped.exe`, never
`openyamm_unit_tests.exe`.

To check by hand whether a deployed binary is stale, compare `oy_run.exe` with
the sources:

```bash
find . -name '*.cpp' -o -name '*.h' | xargs ls -t | head -3   # newest sources
ls -l build-atlas/game/oy_run.exe                              # must be newer
```

## Checklist

```
[ ] copy oy_run.exe over app/3.4/openyamm.exe   (stock kept as .stock-backup)
[ ] copy libgcc_s_seh-1, libstdc++-6, libwinpthread-1 from C:\msys64\ucrt64\bin
[ ] write "3.4" into app/current
[ ] stage mods/interactive_atlas + enabled.yml, quest_locations.txt, *_00_*.lua and eleme.bmp
[ ] launch from the install root and confirm the Development assets and Mods lines
```
