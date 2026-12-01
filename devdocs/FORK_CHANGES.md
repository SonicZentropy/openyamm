# Fork changes

`SonicZentropy/openyamm` is `pjasicek/openyamm` plus the changes below. The fork tracks upstream by **merging**, never
by rebasing, so these stay on top; upstream PRs that have been brought in are listed too. **Add an entry here with
every change**, naming what it changes, why, and where it lives.

## Windows 11 build enablement

Upstream's build assumes Linux. These made a native Windows 11 (MSYS2 UCRT64, GCC 16.2) build configure, compile,
link and run.

- **Line endings.** `core.autocrlf=true` checks the working tree out with CRLF, which breaks the patches in
  `cmake/patches/`: `cmake/BgfxGlUniformCache.cmake` applies each one and then compares the patched source against a
  pinned hash, so a CRLF patch no longer matches and configuration stops with a FATAL "bgfx source does not match the
  pinned patch". Fixed **clone-locally** through `.git/info/attributes` (`*.patch text eol=lf`, `*.m.in text eol=lf`),
  not by editing the tracked `.gitattributes` — that keeps upstream's file untouched.
- **`fcntl` in the cooks.** `fcntl` is POSIX-only, so the four build-invoked cooks failed to import and the build
  stopped. `tools/asset_cook_lock.py` locks with `msvcrt.locking` on Windows and `fcntl.flock` elsewhere; the cooks
  import it instead.
- **Map Studio path comparison.** `core/compile/EditorDocument.cpp` compared `relativePath.native()` against `".."`.
  On Windows `native()` is a `std::wstring`, so that was a `wchar_t` comparison that never matched; it compares the
  parent directory instead. Upstream CI never compiled it: `openyamm_core_compile` is `EXCLUDE_FROM_ALL` and CI runs
  with tests and tools off.
- **Test link.** `tests/CMakeLists.txt` links `winhttp` and `bcrypt` on Windows. The test binary compiles
  `engine/update/HttpTransport.cpp` and links the ffmpeg archives by path rather than through
  `openyamm_engine`/`openyamm_target_link_ffmpeg`, so it does not inherit their private platform libraries; without
  this the Windows link fails on undefined `__imp_WinHttp*` and `BCrypt*`.
- **Images over 2 GiB.** A `RelWithDebInfo` link produced 2.52 / 2.48 GiB executables that Windows refuses to load
  (`Exec format error`; the PE format's practical limit). Linking with `-Wl,-s` gives 38.6 / 54.9 MB that run.
  Upstream CI never sees it (Release build, no tests).
- **Asset cooks are off for ordinary work:** `-DOPENYAMM_COOK_ON_BUILD=OFF`. Two consequences worth knowing: the
  cooks need Pillow, numpy, scipy and PyYAML installed **into CMake's own `Python3_EXECUTABLE`** (installing them
  where a venv's `PYTHONPATH` hides them from the build's `cmd.exe` is not enough), and when they do run they rewrite
  hundreds of committed files under `assets_dev/`. **Never `git add -A` in this tree.**
- **Building tools.** `openyamm_unit_tests` links `game/mm9/*`, `game/ui/*` and `game/outdoor/*` sources directly, so
  changing a widely-included header such as `game/party/Party.h` recompiles roughly 500 objects.

## Test portability

A Windows run reported 9 failing cases and 18 failing assertions that were **entirely host capabilities, not
regressions**. `tests/PlatformTestSupport.h` probes each capability at run time, so the same suite stays honest on
macOS (case-insensitive by default) instead of hiding the assertions behind `#ifdef _WIN32`:

| Family | Why it cannot pass on Windows |
|---|---|
| Case-insensitive names | `Icon.txt` and `iCon.txt` are the same file, so "ambiguous case" states cannot be built and a case-variant lookup resolves |
| POSIX permission bits | every writable file reports `rw-rw-rw-`, so a `0644` assertion fails as `CHECK_EQ( 438, 420 )` |
| Removing an open file | `std::filesystem::remove` throws while the test's own `ifstream` still holds it — scope the stream so it closes first |
| Host line endings | a source-text match on a literal newline misses CRLF (the packager check in `UpdaterTests`) |
| Native path form | `folderUrl("/home/...")` is a POSIX-host question; Windows answers with the drive letter |

Assertion totals move by a few between runs (a directory-scan-dependent case), so the **case count and the
zero-failure status** are the signals to trust.

## Gameplay changes

### Rest and heal 8 hours no longer costs food

Files: `assets_dev/engine/ui/gameplay/rest.yml` (the `RestFoodCostText` element is removed),
`game/gameplay/GameplayScreenRuntime.cpp`, `game/gameplay/PlayerCommands.cpp`,
`game/ui/GameplayPartyOverlayRenderer.cpp`.

The charge, the not-enough-food gate and the panel's food icon and cost are gone, for the party and for co-op guests.
`restFoodRequired` and the `{rest_food_cost}` hook stay registered so MM7's common script and the MMMerge map script
keep resolving their tokens. Whether to delete that plumbing outright is still open.

### The calendar no longer ages the party

Files: `game/party/Party.h`, `game/party/Party.cpp`, `game/gameplay/GameMechanics.cpp`,
`tests/TechnologySkillTests.cpp`.

`Party::setGameMinutes` derived `playedYears` from the clock and aged every member with it. The field, the
derivation and its term in `GameMechanics::characterAge` are gone, so only magic, items and enemy attacks move an
age, through `Character::ageModifier`. **Unnatural aging is deliberately untouched**: an enemy's touch (the
`agingImmune`-guarded path), item and event aging all still work. `playedYears` was never saved, so no save format
change. `TechnologySkillTests` pins the new rule: forty game years leave the age at 18, and a touch of unnatural
ageing still adds its 50.

### Monster gold is collected on death

Files: `game/gameplay/CorpseLootRuntime.h`, `game/gameplay/CorpseLootRuntime.cpp`,
`game/indoor/IndoorWorldRuntime.cpp`, `game/outdoor/OutdoorWorldRuntime.cpp`.

New `takeCorpseGoldOnDeath`, called from the indoor and outdoor death paths right after
`addGuaranteedCorpseItems`. Gold reaches the party the moment a corpse is made, so a kill pays out without a click;
**items still wait in the satchel**, which is a deliberate choice, as is excluding chests and placed world piles.

The placement is the whole subtlety: it is at **corpse creation, not at the loot roll**. `rollMonsterCarriedLoot`
also serves Telepathy's reveal (`m_mapActorRevealedLoot`), so crediting there would pay the party for merely scouting
a monster that is still alive. Crediting at corpse creation also covers all four routes gold takes into a corpse:
the loot table's dice, a drop the loot filter turned into gold, the ruleset's extra drops, and a Telepathy-revealed
roll that is reused at the kill.

It reuses `resolveFoundGold` and `creditFoundGold` rather than calling `addGold` directly, so the MM9 hireling gold
bonus, a follower's share, co-op parties (which `creditFoundGold` also pays), playthrough statistics and the
`gold_received` debug trace all stay correct. `m_pParty` is null-checked, because the loot roll takes a nullable
`Party *` and the headless and co-op paths can reach here without one.

### Banks pay interest

Files: `game/party/Party.h`, `game/party/Party.cpp`, `tests/PartyRegressionTests.cpp`.

The banked balance earns 1% a week, credited into the bank so that it compounds. The hook is
`Party::applyWeeklyItemEffects`, which the shared weekly loop in `Party::advanceTimedStates` calls once per elapsed
whole week - so every continent is covered with no per-world code, and a long rest or a clock jump pays each week
rather than once. It is **floor-only**: `m_bankGold / 100` is credited and no fractional remainder is kept, so a
balance under 100 gold earns nothing. That was accepted deliberately, and it has a useful consequence: **no new
field is saved and no save version changes.** The credit is recorded through the existing `GoldReason::Bank`.

This deliberately overrides MM6-MM8 lore, which states that banks pay no interest; interest is wanted on every
continent. `tests/PartyRegressionTests.cpp` pins all three behaviours: a balance under one hundred earns nothing,
one week pays one percent, and a multi-week jump pays every whole week and compounds - 1000 becomes 1030 over three.

### Ordinary monsters fire straight, so their shots can be dodged

Files: `game/rules/maw/MawCombatRules.cpp`, `game/rules/maw/MawCombatRules.h`, `tests/MawGapTests.cpp`.

In the originals, a mage's fireball or an archer's arrow flew the line it was fired on, so stepping out of that
line was where the player's skill showed. `MawCombatRules::monsterMissileHomingLockRate` instead gave every monster
a 60-degree-per-second lock cone on the party (the base rules already return zero), which made ordinary enemy fire
effectively undodgeable. The override now returns zero unconditionally and independently of the `homingProjectiles`
preference, so an ordinary mage or archer cannot follow a party that moves out of the line.

The steering machinery is deliberately left intact: the party's own missiles keep their 40 rad/s turn, a blaster's
Grandmaster weapon homing is untouched, and a monster authored with the `true_aim` modifier still leads its target
- that is how a turret is meant to behave, and the user asked to keep it. `MawGapTests` now pins the rules-level zero
and still exercises the steering mechanism with an explicit rate, so that code stays covered rather than going dead.

### Q backs out of menus like Escape

Files: `game/app/KeyboardBindings.cpp/.h` (four shared predicates) plus ten call-site files:
`GameplayInputController.cpp`, `GameplayOverlayInputController.cpp`, `GameplayPartyOverlayInputController.cpp`,
`GameplayBattleOrders.cpp`, `GameplayQuickItems.cpp`, `GameplaySoloTalentsPage.cpp`,
`GameplayTransportSchedule.cpp`, `MenuDesignScreen.cpp`, `MainMenuLootFilter.cpp`, `MainMenuScreen.cpp`.

Escape was the only back key, handled in 47 places across 20 files in five different input idioms. Rather than
remap Q at the input layer, `KeyboardBindings` now exposes one cancel predicate per idiom - a scancode, a held
keyboard-state array, a press-versus-previous-state pair, and a frame press-count - and 24 cancel sites use them.

Sites were deliberately left Escape-only where Q would do harm: text-entry fields (typing q must type q), the key
binding capture screen (Q must remain bindable), non-cancel Escapes (cinematic skip, the pending-spell cancel hold,
Arcomage resignation), and synthesized Escape events that are not input handling. Q was already bound to
`KeyboardAction::CastReady`, and that binding still works: the play-time pause-menu toggle deliberately stays
Escape-only so a Q held to quick-cast does not open a menu, while a menu already open still closes on Q.

### Opt-in final-grade controls (Tier 1 of the rendering work)

Files: `game/shaders/fs_cinematic_grading.sc`, `game/render/CinematicGrading.cpp/.h`,
`game/app/GameSettings.cpp/.h`, `game/app/GameApplication.cpp`.

The final grade pass explicitly lifts shadow and midtone detail with the endpoints anchored, which is exactly what
makes the picture look flat. It now also accepts contrast, saturation and a filmic tone map, carried by one new
uniform `u_gradeAdjust`: x is a contrast multiplier about mid-grey, y a saturation multiplier about luminance, z the
tone-map selector and w its strength. The curve is a cheap ACES-style fit, applied after the grade and bloom are
composited so the glow is what gets shaped. All three are gated individually in the shader and in the render pass,
and their defaults (contrast and saturation 1, tone map Off, strength 0) take the original path bit-for-bit unchanged
- this is a dial for the player, not an imposed look.

The settings live in `GameSettings::cinematicGradeAdjustments` as a reusable struct, so a future per-world or
per-weather preset (Tier 2) can override it without re-plumbing. Keys under `[video]`: `cinematic_grade_contrast`
(0..2, default 1), `cinematic_saturation` (0..2, default 1), `cinematic_tonemap` (off/filmic),
`cinematic_tonemap_strength` (0..1, default 0). They are ini-driven; the settings-menu UI is not extended yet.

### Enemy homing is a toggle

Files: `game/content/RulesetOptions.h`, `game/rules/maw/MawCombatRules.cpp/.h`, `game/maps/SaveGame.cpp`,
`game/ui/screens/MainMenuScreen.cpp`, `game/ui/screens/NewGameScreen.cpp`,
`assets_dev/engine/ui/menu/settings_catalog.yml`.

Removing monster homing outright was too blunt: it is worth having both ways. The party's existing "Homing
projectiles" setting could not be reused, because it governs your own missiles and defaults to on, so turning it
off to stop enemy fire would also have stopped yours. Enemy homing is therefore its own preference,
`enemyHomingProjectiles`, default off, with its own row in the settings catalog - reachable in game through Pause
menu, Settings, Preferences, which is the same screen the main menu shows. While it is on, `MawCombatRules`
restores MAW's 60 degree-per-second lock cone for ordinary monsters; off, their missiles fly the line they were
fired on and are dodged by stepping out of it.

The never-homing spell set (Meteor Shower, Sparks, Starburst, Poison Spray, Ice Blast, Shrapmetal) never homes
whatever the toggle says, Standard rules still never home at all, and a monster authored with the `true_aim`
modifier keeps leading its target either way. Savings: the field is saved behind `SaveVersionEnemyHoming` (203),
so a save from before it reads as off and still loads.

### Enemy homing's co-op authority is the host

Files: `game/indoor/IndoorWorldRuntime.h/.cpp`, `game/outdoor/OutdoorWorldRuntime.h/.cpp`.

The enemy-homing toggle from the entry above is per-party preference, so a co-op guest carrying its own world
copy could resolve a monster's missile lock from its own copy of it. The world's runtime now resolves that lock
through `monsterMissileHomingLockRate`, which honours a lock a co-op host decided on the runtime via
`setMonsterMissileHomingLockRate` and otherwise falls back to the acting party's combat rules, which during the
world's AI updates are the host's party. The host publishes the lock it decides while attaching a monster's
missile, so a guest replica steers with the host's enemy-homing rather than its own copy of the preference.

Steering itself was already host-owned - the homing a guest steers with arrives on the projectile from the host - so
the gap was in who resolved the lock, and that is what this closes. No ruleset, settings or save change.

### Party rotation is a toggle, and it persists

Files: `game/party/Party.h/.cpp`, `game/app/GameSettings.h/.cpp`, `game/app/GameApplication.h/.cpp`,
`game/app/KeyboardBindings.h/.cpp`, `game/ui/MenuSettingsModel.cpp`,
`assets_dev/engine/ui/menu/settings_catalog.yml`, `tests/PartyRegressionTests.cpp`.

An action used to move the selection to the next ready member unconditionally (eleven call sites). A player who
wanted to keep working a chosen member had to re-click the portrait after every swing. There is now a
`gameplay.party_rotation` setting, in `settings.ini` and on the settings screen, with a **Party Rotation** key on the
Keyboard screen's Gameplay page so it can be flipped mid-fight.

That key is one of three the fork moved out of the hidden binding table onto the Keyboard screen, where they can be
picked with the mouse instead of hand-editing `settings.ini`: **Fast Mode** (Gameplay, left row 7), **Party Rotation**
(Gameplay, right row 7) and **Gather Loot** (Gameplay 2, right row 7). The screen draws its rows from the binding
table rather than from the layout YAML, and row 7 fits above the footer (the table starts at y=149, rows are 24 high,
the footer rule is at y=350). `MenuSettingsTests` now pins the grid: no two visible bindings may share a page, column
and row, and those three actions must stay off the hidden list.

The setting is a preference, not a rule: `Party::switchAfterAction()` calls `switchToNextReadyMember()` only while
rotation is on. The five rotations that follow a *successful action* - a hireling's attack, a battle-order cast
started, melee recovery paid, an upkeep potion drunk, an upkeep spell cast - go through it. The four safety rotations
that move off a member who cannot act still call `switchToNextReadyMember()` directly, so turning rotation off can
never leave the party stuck on a dead or out-of-reach member.

Persistence is the setting's, not the save's: no `SaveVersion` and no fork save tag. The toggle writes `settings.ini`
and the settings screen writes it through the usual path; both reach the live party immediately
(`applyCurrentSettingsToActiveRuntime`) and a fresh party at `applyWorldManifest`, so the choice survives a map change,
a save/load and a restart.

### Divine Intervention ages the caster

Files: `game/party/PartySpellSystem.cpp`, `tests/SpellRegressionTests.cpp`.

The shipped `spells.txt` gives Divine Intervention its price: the gods exact a decade of age on the
caster for each cast. The spell handler cleansed and restored the party, so the debt silently vanished.
It now adds the caster magical age a decade per cast, through the same `ageModifier` every other magical
age source uses, so an item with the Aging Immunity flag still holds and the ageing feeds the same stat
brackets the original age scaling uses.

The price is the caster alone: the party keeps the full heal, cleanse and spell point restore, only the
one who prayed pays.

### The party member homing follows the player homing preference

Files: `game/rules/CombatRules.h/.cpp`, `game/rules/maw/MawCombatRules.h/.cpp`, `game/outdoor/OutdoorWorldRuntime.cpp`,
`game/indoor/IndoorWorldRuntime.cpp`, `tests/MawGapTests.cpp`.

The enemy homing toggle above gave monsters a switch; the party member homing never had the
matching one, because the engine steered it through `partyMissileHomingTurnRate`, which the engine rules
answer (Standard: straight) or, for MAW, the player homing preference at 40 rad/s - and nothing let that
preference turn the steering off.

The preference now also answers `CombatRules::partyMissileHomingEnabled`, consulted by both world
runtimes before attaching a party member homing missile: with the preference on the missile steers (at the
rules turn rate, or the weapon Grandmaster homing rate when the weapon mastery grants it); with it off the
missile flies the line it was fired on, so the party dodges by stepping out of it, exactly as it already did
against a monster.

No save, settings or asset change: the field already existed. It is the missing half of the toggle above.

## Save format

### This fork's own fields travel in a trailing block

Files: `game/maps/SaveGame.cpp`, `tests/RulesetTests.cpp`.

`SaveVersion` is one counter that this fork and upstream both increment from the same base, so
every sync makes the two claim one number for two different layouts. The sync that brought in
upstream's 203-206 did exactly that: our enemy homing flag and the atlas observations held 203
and 204 while upstream used the same numbers for an outdoor spawn's yaw and the two implant
changes. The text merged cleanly, only the numbers disagreed, and a save stamped 203 would have
been read against the wrong layout with every field after it landing in the wrong one and nothing
to say so.

So the fork's fields no longer take a number. They travel in a tagged block appended after the
shared stream — `FORK`, the block's own version, a tag count, then tag/length/payload triples —
and `SaveVersion` stays equal to upstream's. Adding a fork field is a new tag: it moves no byte,
needs no version, and cannot collide with an upstream sync. A save without the block reads the
fields at their defaults, which is what the old version gates did. An unknown tag is skipped by
its length and a block version from the future is ignored, so a newer build's additions never
cost a save; the block is applied to a copy and committed only on success, so a corrupt one costs
the fork's own fields rather than half of them.

**Landmine:** anything that reasons about save bytes from the end of the file must drop the block
first. The old-save tests imitate older formats by cutting bytes and locating fields by search,
so they call `stripForkBlock`. Both bugs found while landing this were of that shape — a probe
save compared against an unstripped copy, and a size measured before the strip used against one
taken after.

## Known technical debt

- **Enemy homing has no co-op replication.** `enemyHomingProjectiles` is ruleset state, so a guest's replica derives
  it from its own copy of the ruleset rather than from the host. If a host and guest disagree about the toggle, their
  monster-missile behaviour can diverge. Nothing breaks and the default is off; the co-op projectile message
  (`game/coop/ReplicaWorldCalls.cpp:242`) carries only weapon homing on party shots, so the toggle never crosses the
  wire. Not worth fixing while co-op is unwanted, but it is a real gap and should be closed if co-op ever matters.

## Known technical debt

### The scenario runner's heap corruption is papered over, not fixed

The scenario context in `game/scenario/ScenarioRunner.cpp` is heap-allocated and deliberately never
freed. **This is a workaround for real heap corruption, not a design choice** — the reasoning is
written at the allocation so nobody "tidies it up" back into a crash.

What is known, from probes rather than theory:

- Every headless scenario ran all its steps and reported them, then segfaulted while the run's
  context was freed. Twenty of twenty exited 139, so no caller could read a result from the status.
- **No destructor is at fault.** Instrumenting each step of the runtime driver's and the game
  application's teardown showed every one completing. Releasing the driver's *allocation* is what
  faults, meaning the allocator already considered the heap corrupt by then.
- Leaking that allocation made the run exit 0 and print `Scenario passed`; a run that never builds
  a `GameApplication` (`--headless-validate-scenario`) does not corrupt anything.
- **Interactive play is unaffected** — quitting from in-game shuts down cleanly. That is what
  scoped this to the scenario path and made the workaround acceptable.

So something during a scripted run writes outside an allocation. It has not been found. The
workaround is right for a batch command that exits immediately, but the corruption is still there,
and anything that later runs many scenarios in one process (a suite driver, a test harness that
loops) will meet it as a crash or as silently damaged state. Finding it wants a page-heap or an
Application Verifier run, which has not been done.

## The Interactive Atlas

The MM6/MM7/MM8 in-game map database, built on the atlas presentation layer. It is
gated behind `OPENYAMM_WITH_ATLAS` and its data lives in `assets_dev` because the
installed packs do not carry it, so an installed copy needs the overlay described in
`devdocs/DEPLOYING-TO-A-WINDOWS-INSTALL.md`.

Getting it to render took five separate defects. They were independent, which is why
each fix kept revealing the next — read the symptom table before touching any of it.

| Symptom | Cause |
|---|---|
| no Atlas button in the journal Map tab | flag computed before settings arrived |
| button present, no data | overlay data never mounted |
| tiles resolve but draw nothing | art painted **under** the tile button |
| tiles blank, no trace line for one map | record classified `Dungeon`, skipped |
| markers look like a dot-stamped glyph | `button(..., &marker)` plus own label |

### The availability flag is computed when settings arrive, not before

`IndoorGameView`/`OutdoorGameView` hold a **by-value** `GameSettings m_settings =
GameSettings::createDefault()` and hand the runtime a pointer to that copy at
`bindSettings()`, while the real values only arrive later in `setSettingsSnapshot()`.
The flag was computed in `resetOverlayInteractionState()` in between, so it always
read `false` and the button never appeared whatever the toggle said.

`refreshInteractiveAtlasAvailability()` now recomputes it from both
`setSettingsSnapshot()` paths, and `resetOverlayInteractionState` defaults the flag to
unavailable and guards `m_pSettings != nullptr && hasDataRepository() &&
hasCurrentMapFileName()`. Those guards are load-bearing: `settingsSnapshot()` is
`return *m_pSettings;` and teardown nulls it, and `GameSession::data()`'s assert is
compiled out under `NDEBUG` — unguarded, this was a SIGSEGV during
`IndoorGameView::shutdown()`.

### `--extra-mount` must be honoured in the packaged branch

An installed copy ships `index.json`, so `AssetFileSystem::initialize` takes the
packaged branch, which mounted language, named mods and `mods/` but **not**
`extraMountRoots` — the loop only existed in the loose-folder branch. An overlay could
add files the packs lacked but never replace one they ship, which is the common case
(`engine/ui`, `engine/data_tables`). The loop was added to the packaged branch.

This is an engine fix, not an atlas workaround: the flag's own help text already
promised the behaviour.

### Region thumbnails resolve through the icon scale tiers

`AtlasScreen::regionTexture()` built `worlds/<world>/icons/<stem>` and probed
`.png`, `.bmp` and `.pcx` with `exists()`. The art ships **inside a scale tier** —
`worlds/mm8/icons_x2/out01.bmp` — and no plain `icons/` directory exists in the packs
or in `assets_dev`, so every probe missed and each region tile drew its outline and pin
dot over empty space.

It now resolves through `findCookedOrImageAssetPath()`, which searches the tiers, the
cooked `.oytex` files and matches case-insensitively.
`AssetFileSystem::resolveVirtualPathCandidates` already rewrites an `icons` directory to
`icons<suffix>` across the icon packages, so passing `icons` is correct and needs no
`_x2` literal.

### Art is painted after the tile's own button, not under it

`button(..., "button_square", ..., &marker)` fills the whole hit area — which is
exactly the tile rect — with an opaque plate, then stamps a dot glyph. The thumbnail
was drawn first, so the plate covered it and every Guide-mode tile read as a large
bordered square with a mark in the middle.

Order is now: resolve art → button skin → thumbnail → outline → marker, with the
button's own glyph suppressed when a thumbnail covers the tile.

### An overview placement is tiled whatever the record kind

`isOutdoor()` decides `Region` vs `Dungeon` from `ends_with(".odm")`. MM8 ships its
**Plane of Earth** as `eleme.blv` while Air, Fire and Water are `.odm`, so it became a
`Dungeon` and the tile loop skipped it — it was *absent* from the atlas next to the
other three planes.

It genuinely is an indoor scene (`eleme.scene.yml` says so), so reclassifying the map
was the wrong fix and was reverted. The atlas presentation, which is what draws,
positions `eleme.blv` at `[0.92, 0.32]` with no parent — the only top-level positioned
`.blv` in MM6, MM7 or MM8. The tile is now gated on `kind == Region || region.position`,
and the **art lookup stays gated separately** so a tile with no shipped art costs
nothing per frame.

### `button(..., &marker)` always paints a dot

Both pin loops drew their own content into the marker rect — the site pins a location
count or `B`/`C`/`D`/`T`/`N`, the feature pins a count or a kind letter — and then
`button()` stamped a dot on top, so every marker read as a digit with a blob through
it. Passing `nullptr` keeps the plate and hit area and draws no glyph.

Three call sites hit this. Any Atlas marker that "looks like a weird icon" is two
layers in one rect, not bad art.

### Plane of Earth's thumbnail is generated

No `eleme` image exists in any pack — 562 icon stems in MM8 and `elem*` is exactly
`elema`, `elemf`, `elemw` — so `assets_dev/worlds/mm8/icons_x2/eleme.bmp` is generated
from Water's looping landmass, rotated and mirrored so it is not a recognisable copy of
its neighbour, then remapped to earth tones. PNG bytes under a `.bmp` name, which is
what every one of those `.bmp` files already is.

### The pin glyph where the art was missing

`MenuDesignScreen` drew the map pin from `omenu_disk.png`, which was never shipped, and
logged a miss per frame — 31,600 identical lines in one session. It now draws
`omenu_glyph_dot.png`, the shipped file that is the same mark at that size.

## Imported upstream work

- **PR #29, "Engine changes from the Amber Island port"** (branch `amber-core`, 24 commits, 95 files): merged clean.
  It overlapped six files this fork had already changed — `game/party/Party.cpp`, `game/party/Party.h`,
  `game/gameplay/GameplayScreenRuntime.cpp`, `tests/AssetFileSystemTests.cpp`,
  `tests/HouseDialogueRegressionTests.cpp`, `tests/CMakeLists.txt` — so the merge was verified by invariant
  afterwards: the aging removal, the rest-food removal, the test guards and the Windows test link all survived.
  A clean `git merge-tree` only proves the text merged; it says nothing about whether the result still works.

- **PR #5, "SDL gamepad support for gameplay and the menu cursor"** (commit `c43b738f6`, 14 files, +1120/-3): brought in as a merge. Seven files conflicted and were **re-anchored, not taken wholesale**, because the PR branched long before our main: its button table maps Back to the action upstream has since renamed from `Quest` to `Inventory` (whose settings key is still `quest`; `QuestBook` is a different, newer action, and using it would have compiled cleanly while silently changing what the button does), its `game/CMakeLists.txt` names `app/GprofControl.cpp` where this tree has `app/ProfilingControl.cpp`, it sets `preseedParty` to a default upstream has since changed, it writes settings through an output stream our main has replaced with the `serializer` API, and its touch block lacks the `OPENYAMM_IOS` condition ours carries. `git rerere` recorded all seven resolutions (seven entries in `.git/rr-cache`), so a later sync that meets the same conflict replays them. Verified by a clean build and the focused gamepad and settings tests (5 and 35 cases), including the ini round trip that covers the `[gamepad]` write side.

## Decided, not built

- **Bank interest**, 1% per week compounding, in the shared weekly loop so it covers every continent. Open: rounding
  (exact compounding needs a hundredths field and a save bump) and whether to override MM6-MM8 lore, which says
  banks pay no interest.
- **Remove projectile homing.** In the originals spells, arrows and the rest did not track their target, so skilled
  play could dodge; a modded homing change appears baked in.
- **Divine Intervention's caster aging.** Shipped `spells.txt` specifies aging the caster 10 years, but no spell in
  the codebase ages its caster and the DI handler only resets conditions and restores HP/SP — this needs **adding**,
  not preserving.
- **Q cancels like Escape.** There is no central cancel key: 47 raw `SDL_SCANCODE_ESCAPE` references across 20 files
  use at least five different input idioms, so this is a design choice, not an alias.

## Landmines learned the hard way

- `grep -c` exits 1 when the count is zero, which silently truncates an `&&` check chain mid-run.
- Windows will not relink a binary that is still running; a suite in flight blocks the next build.
- A backslash escape written into a patch tool's search or replacement text can arrive as a real control character
  and split a C++ string literal across two lines. Keep escapes out of patch text, or end the search before them.
