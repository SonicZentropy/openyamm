# EvilYAMM

> **EvilYAMM is a fork of [OpenYAMM](https://github.com/pjasicek/openyamm).** The name is a joke, not a threat:
> it is Open Yet Another Might and Magic with the fork's own opinions bolted on. Everything upstream ships is
> here, synced to **v3.6**, plus the changes in
> [What EvilYAMM adds](#what-evilyamm-adds-on-top-of-upstream) below.
>
> Upstream has said it will not take the Interactive Atlas, so this fork carries it outright rather than
> proposing it. The Atlas port's own notes are in [ATLAS_PORT.md](ATLAS_PORT.md); the last upstream merge is
> recorded in [devdocs/UPSTREAM_SYNC_LOG.md](devdocs/UPSTREAM_SYNC_LOG.md).

OpenYAMM is Open Yet Another Might and Magic: a modern C++ reimplementation of
Might and Magic VI, VII, and VIII, inspired by MMMerge and built on an engine
that started from Might and Magic VIII. EvilYAMM is that engine with this fork's
changes on top.

It uses the original game data with HD artwork, 3D monsters, a new interface,
modern rendering, and UX improvements.

![A ship and its reflection at Emerald Island](res/showcase/world-emerald-island.webp)

## Status

EvilYAMM is playable across Might and Magic VI, VII, and VIII, including
continent travel between the games. Windows, Linux, Android, macOS and iOS builds
are supported.

The games share combat, spells, dialogue, quests, inventory, party state, and
save/load systems. Development is active, with ongoing work on gameplay
compatibility, polish, tooling, and the editor.

A rebuild of Might and Magic IX as a fourth continent is in progress. It is not
part of the releases yet.

This fork tracks upstream closely. `git log upstream/main..main` is the complete record of what it adds.

## Features

- 3D animated monsters and NPCs across all the games
- HD textures, items, equipment, portraits, and interface backgrounds
- Blended terrain, grass, a new sky, rain and snow
- Water reflections, lightmaps, shadows, and 3D decorations
- New spell and hit effects
- New HUD, menus, inventory, dialogue, and journal screens
- Real-time and turn-based combat, with battle orders for each party member
- Enemy health bars, floating damage, and party recovery indicators
- Interface in English, Czech, German, Spanish, French, Polish, Russian and Chinese
- Optional MAW ruleset
- Android touch controls and context actions

## Screenshots

### Worlds

**New Sorpigal**

![New Sorpigal from above](res/showcase/world-new-sorpigal.webp)

**Dagger Wound Island at dusk**

![Palm trees and huts on Dagger Wound Island under a red evening sky](res/showcase/world-dagger-wound.webp)

**Snowfall in the Frozen Highlands**

![Snow falling on the town in the Frozen Highlands](res/showcase/world-frozen-highlands.webp)

<details>
<summary>More worlds</summary>

**Free Haven**

![Free Haven and its harbor](res/showcase/world-free-haven.webp)

**Shadowspire**

![The town of Shadowspire under a grey sky](res/showcase/world-shadowspire.webp)

**Ravenshore and its crystal**

![The red crystal in the middle of Ravenshore](res/showcase/world-ravenshore.webp)

</details>

### Combat

**Red dragon and wyrm in Dragonsand**

![A Fireball bursting next to a flying red dragon, with a wyrm on the ground](res/showcase/combat-dragon.webp)

**Meteor Shower on two Titans in the Bracada Desert**

![Meteors falling around two Titans in front of a stone arch](res/showcase/combat-titans.webp)

**Lightning Bolt through a goblin pack**

![Lightning Bolt hitting goblins and a goblin shaman, with health bars and damage numbers](res/showcase/combat-goblins.webp)

### Interface

**Inventory**

![Inventory and paperdoll of an Arch Mage](res/showcase/ui-inventory.webp)

**Spellbook**

![The Fire Magic page of the spellbook](res/showcase/ui-spellbook.webp)

**Battle orders**

![Battle Orders window with an Incinerate order and its conditions](res/showcase/ui-battle-orders.webp)

<details>
<summary>More interface screenshots</summary>

**Party creation**

![Party creation screen with attributes, skills and the paperdoll](res/showcase/menu-party-creation.webp)

**Main menu**

![Main menu](res/showcase/menu-main.webp)

**Choosing the starting continent**

![Enroth, Antagarich, Jadame and Chedian as starting continents](res/showcase/menu-continents.webp)

**Quick reference**

![Quick reference with the party's level, HP, SP, attack and skills](res/showcase/ui-quick-reference.webp)

**Scrolls carried by the party**

![Scroll list opened from the bottom bar](res/showcase/ui-scrolls.webp)

**Resting**

![Rest screen with the hourglass](res/showcase/ui-rest.webp)

**Dialogue**

![Conversation with S'ton at the start of Might and Magic VIII](res/showcase/ui-dialogue.webp)

</details>

### Might and Magic IX rebuild (in progress)

**Thjorgard**

![Cobbled plaza in front of the Thjorgard town hall](res/showcase/mm9-thjorgard.webp)

**Skeleton Warriors in Thjorgard**

![Skeleton Warriors hit by a Fireball in a Thjorgard street](res/showcase/combat-mm9-skeletons.webp)

**The inn at Drangheim**

![Innkeeper behind the bar of the Drangheim inn](res/showcase/mm9-drangheim-inn.webp)

### Android

<details>
<summary>Android screenshots</summary>

**Touch controls**

![Android gameplay in New Sorpigal with touch controls](res/showcase/android-gameplay.webp)

**Shop interaction**

![Touch targeting and the shop interaction button](res/showcase/android-shop.webp)

**NPC interaction**

![NPC target highlight and the conversation button](res/showcase/android-npc.webp)

</details>

## What EvilYAMM adds on top of upstream

Everything below is fork-only. `git log upstream/main..main` is the complete record; the last upstream merge
is in [devdocs/UPSTREAM_SYNC_LOG.md](devdocs/UPSTREAM_SYNC_LOG.md).

### The Interactive Atlas

Upstream will not take it, so it lives here.

- A playable in-game world atlas: region tiles, pins, fog from what the party has actually explored, search
  over discovered places, and per-region art, with an Atlas button on the journal.
- **Full MM6 coverage.** The MM6 catalog began as a two-dungeon pilot and now covers the whole of Enroth: all
  fifteen outdoor regions with anchors read off the labelled continent overview, and forty dungeons hung off
  the region whose authored entrance leads to them. Anchors were checked against every up/down/left/right rule
  in `outdoor_travels.txt` — all 34 agree — so the map matches the travel table rather than a guess.
- MM6 place knowledge wired like MM7/MM8: site references, item rewards, NPC topics and autonotes for every
  MM6 map that has events, staged onto an install by `tools/stage_atlas_overlay.py`.
- `tools/check_mm6_atlas_catalog.py` validates a catalog against the shipped tables: unique rows, distinct
  in-range anchors, resolvable dungeon parents, travel-table agreement, and exact agreement with the maps that
  ship geometry.
- The Atlas opens only for a world that ships a catalog, instead of falling back to another world's map.

### Party and companions

- **Leave a member at the Adventurer's Inn** by clicking their portrait in the inn roster; take them back later
  with Hire.
- **Park a hired follower at a tavern.** A follower with a profession can be told, from its own dialogue, to
  wait at the tavern: it leaves the follower panel, becomes a tavern resident and is rehired there. Its wage and
  its share of found gold stop while parked and resume on rehire, and the park survives save/load per region.
  Story followers (the Lua `AddFollowerNpc` cast — Nicolai, Loren, the Golem) are refused, because their events
  own them.
- **Catch-up experience.** A member five or more levels behind the party's highest earns double its share until
  it closes the gap, so a character parked at the inn comes back usable.
- **Party rotation is a toggle.** A key on the Keyboard screen's Gameplay page stops the selection moving to the next
  member after an action, so you can keep working one character; the choice is kept in `settings.ini`. The game still
  moves on when the active member cannot act, so turning it off cannot strand combat. **Fast Mode** and **Gather Loot**
  are now bindable on that screen too, instead of only through `settings.ini`.
- **Vanilla-style NPC rosters.** Random map NPCs re-roll on load as in the originals; tavern hires refresh once
  a week.

### Combat and battle orders

- **Homing is a setting, not a hardcoded rule.** Ordinary monsters fire straight, so their shots can be dodged;
  the enemy-homing toggle is the ruleset's. Party member homing follows the player's own homing preference,
  including turning the steering off entirely.
- **Upkeep Healing** heals at 100 %, and an ally's HP condition on the battle-order slider reaches 100 %. A
  full-health party is never healed.
- Divine Intervention ages the caster a decade.
- Monster gold reaches the party the moment its corpse is made.

### Convenience

- **Console map refill** repopulates whichever area the party is standing in.
- Quicksave slots, sell trash, a workbench that keeps mixed potions, upkeep auto-brew.
- Torch Light by day gives full shade in a closed space; baked outdoor lighting darkens the fog over covered
  points.
- Characters no longer age with the calendar; resting 8 hours no longer costs food.

### MAW ruleset work

Ruleset corrections and additions, shipped as named content rather than edits to the base tables:

- **Ascension and Learning split.** Ascension keeps its own skill id and the caps the Learning slot carried;
  Learning returns on its own id, open to every class at Grandmaster and paying experience again.
- **Skill caps:** Clerics reach Expert Plate Armor, Master Regeneration and Master Ascension; Seraphim reach
  Grandmaster Regeneration; Death Knights reach Grandmaster Spear.
- **Regeneration** is learnable by Cleric and Seraphim, and purchasable.
- Banks pay one percent a week, floored, on every continent.
- Per-map boss affix exclusions; a `place_mon` boss is its group's one boss.

### Engine, save format and event scripting

- **The fork's own save fields travel in a tagged block after the shared stream** (`ForkSaveBlockMagic`), so
  `SaveVersion` stays equal to upstream's and a save remains interchangeable in both directions.
- Event Lua grew what the fork's scripts and the Atlas need: `evt.GetCurrentMapFileName`, `evt.QuestGold`,
  `evt.SetTopicTitle`, can-show actors and their health, spell lessons and scripted dialogue control,
  `evt.StartSparring` / `evt.EndSparring`, `evt.RemoveMapItem`, live NPC summons, bounded actor healing.
- Actor profiles: world-declared base content for particular actors. World loot pools: `world.yml` names the
  pool a world's items join. Icon package policy for several tiers in one package.
- Imported upstream PRs #5 (SDL gamepad) and #29 (Amber Island engine changes) are live here.
- **Headless verification.** `tests/scenarios/` carries fork scenarios — including a full MM6 boat crossing and
  an outdoor→indoor map-change probe that guard map-transition crashes.

## Named mods

Single-player balance choices ship as named mods rather than edits to the base tables, so they can be switched
off. The console's `mods` command shows the state; `mods enable <id>` takes effect at the next start. See
[devdocs/NAMED_MODS.md](devdocs/NAMED_MODS.md).

| Mod | What it does |
| --- | --- |
| `interactive_atlas` | The Atlas presentation tables, per-map event sidecars and quest locations (MM6/MM7/MM8). |
| `maw_ascension` | MAW's Ascension skill and its teacher lessons. |
| `necromancer_shield` | Necromancers and Liches may learn Basic Shield and equip one. |
| `dark_elf_mind_magic` | Dark Elf and Patriarch reach Master Mind Magic — which is what lets a Dark Elf cast MAW's Meditation spell at all, since that spell is Mind Magic. |
| `mm6_item_secrets` | MM6's wall-hidden item decorations pulse, so a secret is findable without clicking every wall. |
| `inn_party_swap` | The Adventurer's Inn layout that makes room for the party row to leave a member. |

## Building this fork

Upstream's build instructions apply, with two Windows traps worth knowing:

- `cmake` is only on `PATH` inside the MSYS2 UCRT64 login shell:
  `C:/msys64/usr/bin/bash.exe -lc 'export MSYSTEM=UCRT64; source /etc/profile; cmake ...'`
- After changing a widely included struct — anything inside `EventRuntimeState` counts — an incremental build
  can link objects that disagree about its layout, and the result faults in a destructor somewhere unrelated.
  Rebuild with `--clean-first`, then check nothing is stale:
  `find build-atlas/game -name '*.obj' ! -newermt "$(stat -c '%y' game/events/EventRuntime.h)"` must be empty.
  `ninja -C build-atlas -t deps <object>` proves a translation unit's dependency on a header was recorded at all.

The fork's own notes: [deploying to a Windows install](devdocs/DEPLOYING-TO-A-WINDOWS-INSTALL.md),
[upstream sync log](devdocs/UPSTREAM_SYNC_LOG.md), [everything this fork changes](devdocs/FORK_CHANGES.md).

If you run a fork build inside an upstream install, the updater compares `app/current` against upstream's
published release. Nothing is wrong with the check — point `app/current` at the version you actually built, as
described in the deploy notes, and the notice stops.

## Assets

Development assets are loaded from:

```text
assets_dev/
```

The default development layout is:

```text
assets_dev/
  engine/             shared tables, scripts and presentation
  worlds/mm6/         world-local maps and presentation
  worlds/mm7/
  worlds/mm8/
```

Runtime packages can be distributed as ZIP archives under:

```text
assets/
```

The engine keeps practical original asset formats such as TXT gameplay tables, BMP-style
art assets, WAV sound effects, MP3/FLAC music, and OGV video. Legacy archive and video
container formats are replaced for runtime use.

Runtime assets and the prebuilt Android sprite profile are stored directly
in Git, so a normal clone can build and launch against `assets_dev` and CI can package
Android without texture encoding or Git LFS. The lossless sprite inputs, creature
master bank, original extractions and editor assets are optional local authoring
data. See [asset storage and optional review tools](tools/ASSET_STORAGE.md).
The MM9 world payload is currently local and is excluded from the portable checkout.

## Building from source

The engine uses C++20, SDL3, bgfx, PhysicsFS, FFmpeg, and Lua. Gameplay tables
use tab-separated text, and scene and UI layouts use YAML.

Native macOS and iPhone/iPad builds (Metal renderer, `.app` bundles, the touch
interface on iOS): see [Building for macOS and iOS](BUILDING-APPLE.md).

Requirements:

- CMake 3.22 or newer
- C++20 compiler
- Git and Python 3.11 or newer
- standard native build tools for your platform

CMake fetches and builds the project dependencies, including Lua 5.4. A separate
system Lua development package is not required.

Configure and build:

```sh
cmake -S . -B build
cmake --build build --target openyamm -j25
```

Run:

```sh
./build/game/openyamm
```

Build tests:

```sh
cmake --build build --target openyamm_unit_tests -j25
./build/tests/openyamm_unit_tests
```

Map Studio, the map editor (`openyamm-studio/`), builds in its own tree; see its
[README](openyamm-studio/README.md):

```sh
openyamm-studio/build.sh
```

## Visual Checks

For repeatable visual checks, see [Desktop runs and native screenshot tours](tools/RUN_GAME.md).
The game can save PNGs directly through bgfx, including the HUD, on Wayland or X11. Use the debug
console command `screenshot [name]`, launch-time capture settings, or a YAML tour to capture several
camera poses in one run. Ready-to-run MM6/MM7/MM8 water viewpoints are in
[`tools/screenshot_tours/`](tools/screenshot_tours/).

## Releases and Updates

**This fork publishes no releases.** Releases are upstream's business: they are built, checked, signed and
published by the
[Packages](https://github.com/pjasicek/openyamm/actions/workflows/packages.yml) workflow when a `vX.Y` tag is pushed
(after an approval), to `https://jasicek.net/openyamm/` and GitHub Releases; see [Releases](packaging/RELEASE.md) and
[Incremental updates](packaging/UPDATER_PLAN.md). Every push to `main` builds and checks the same packages without publishing.

Players download a small package: `OpenYAMM-X.Y-windows-x64.zip`, `OpenYAMM-X.Y-linux-x64.tar.gz` (any distribution
with glibc 2.35 or newer; everything else is linked into the game) or the Android APK. The first start downloads the
game content, and the game updates itself afterwards, downloading only the content packs that changed.

On Windows and Linux, saves, `settings.ini` and `openyamm.log` live in the extracted folder next to the game, and
updates never touch them; on Android they live in the app's external storage. `settings.ini` holds only the values a
player changed; every other setting follows the game's defaults, including defaults a later release changes. The Load
screen imports saves from another installation folder and opens the data folder. Each run rewrites `openyamm.log` with
everything the game prints, so a failed start or a crash can be diagnosed without a console; headless commands keep
no log file.

## Useful CMake Options

```text
OPENYAMM_BUILD_TOOLS=ON       Build asset and data tooling
OPENYAMM_BUILD_TESTS=ON       Build unit tests
OPENYAMM_DEV_ASSETS_DIR=...   Override the development asset directory
OPENYAMM_USE_SYSTEM_SDL3=ON   Use an installed SDL3 package
```

## Repository Layout

```text
engine/              shared runtime systems
game/                game application and gameplay systems
core/                code the game shares with Map Studio (map formats, scenes, collision, map builds)
tools/               asset cooking, reusable review apps and development tools
tests/               unit and regression tests
assets_dev/          development asset root
assets_cooked/android/sprites_new/  prebuilt Android creature GPU packages
assets_source/       optional authoring banks (local; selected binaries can use LFS)
assets_editor_dev/   optional local editor asset root
level_generation/    optional local generation projects (excluded from Git)
reference/           local behavioral/data references (excluded from Git and LFS)
res/                 README screenshots
```

## License

OpenYAMM's original source code, build scripts, tests, and documentation are licensed under the
**GNU General Public License, version 3 or later** (`GPL-3.0-or-later`), unless otherwise stated.
Copyright (C) 2026 Petr Jasicek (pjasicek).

EvilYAMM is a fork of that work and carries the same license. The fork's own changes are covered by it too;
upstream's copyright and attribution are unchanged and must be preserved by anyone redistributing this fork.

See [LICENSE](LICENSE) for the full license and [COPYRIGHT](COPYRIGHT) for the attribution and scope.
Distributors must preserve the applicable copyright notices and make the corresponding source available
as required by the GPL. OpenYAMM and EvilYAMM are provided without warranty.

Third-party dependencies retain their own licenses. Original Might and Magic assets, imported game data,
and their converted or restored versions are not covered by the OpenYAMM code license; their distribution
requires the appropriate rights from their respective rights holders.

## Credits

OpenYAMM builds on years of work and research from the Might and Magic community,
with thanks due to:

- Petr Jasicek (pjasicek) and the OpenYAMM contributors — the engine, the worlds, the tooling and most of
  this codebase are theirs. EvilYAMM is a fork and upstream is not responsible for any of it.
- the OpenEnroth development team
- Rodril and all MMMerge contributors
