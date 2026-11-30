# Upstream sync log

## 2026-11-30 — v3.5 → v3.6

- **Upstream:** `pjasicek/openyamm`, tag **`v3.6`** = `83c23ef71f` (2026-11-29). `upstream/main` was one commit further
  (`e5d1cd00ce`, Hesper decoration lights); the tag was taken as the release point.
- **Branch:** `sync/upstream-2026-11-30`, merge commit `a3d2b9bd15`. `main` was not moved.
- **Ranges:** 39 upstream commits merged into 97 fork commits.
- **Build:** `BUILD_EXIT=0`, 473 targets, `openyamm.exe` linked 16:54. Binary verified with the dependency sweep
  (`ninja -t deps` per object): **0 stale dependents** of `game/events/EventRuntime.h` and
  `game/outdoor/OutdoorWorldRuntime.h`.
- **Deployed:** `app/3.5/openyamm.exe`, sha256 `ebff2acc…`, previous build kept as `openyamm.exe.pre-v36`.

### Conflicts (4 files)

| File | Shape | Resolution |
| --- | --- | --- |
| `devdocs/maw/DEVIATIONS.md` | both sides appended to the numbered deviation table; upstream added DD-206/207/208, the fork's row was also 206 | kept all four; the fork's "Learning and Ascension" row renumbered to **209** |
| `game/scenario/ScenarioYamlLoader.cpp` | both added assert keys to the same list | union: upstream's `recovery_progress`, fork's `sparring`, `status_text` |
| `tests/EventScriptingTests.cpp` | both appended independent `TEST_CASE`s | kept both sides (37 cases in the file) |
| `game/outdoor/OutdoorWorldRuntime.cpp` | both added an independent guard to the same `if` | union: fork's `!partyProjectileDuringSparring` and upstream's `!GameplayProjectileService::blastSparesParties(projectile)` |

### Verification

Headless scenarios against the merged binary (`--asset-root <install>/app/3.5`):

| Scenario | Result |
| --- | --- |
| `mm6/boat_to_misty_islands.yml` | PASS (12/12) |
| `mm6/probe_outdoor_to_indoor.yml` | PASS (5/5) |
| `tests/scenarios/mods/named_mod_on.yml` | PASS |
| `tests/scenarios/mods/named_mod_off.yml` | PASS |
| `tests/scenarios/rulesets/follower_keys.yml` | PASS |
| `tests/scenarios/dimensional_travel_pedestals.yml` | PASS |
| `tests/scenarios/mm6_new_sorpigal_local_faction_relations.yml` | PASS |

`tools/check_mm6_atlas_catalog.py`: all checks passed (66 rows, 34 travel edges, 0 violations).

### Outstanding

- **Unattributed working-tree edits, left untouched and uncommitted.** Seven paths appeared in the checkout between
  17:02 and 17:06 (after this merge commit at 16:36): `game/gameplay/HouseServiceRuntime.{h,cpp}` (a `BuyMax`
  shop-stock action and a `quantity` parameter), `game/gameplay/GameplayOverlayInputController.cpp`,
  `tests/HouseDialogueRegressionTests.cpp`, `devdocs/FORK_CHANGES.md`, `game/coop/CoopSession.cpp`, `assets_source`.
  They are not part of this sync and are not in the deployed binary, which was built at 16:54.
  They do not compile as they stand: `HouseServiceRuntime.cpp` repeats the default argument
  `size_t quantity = 1` that its header declaration already gives (a default belongs on the declaration only).
  Owner to confirm and finish.
- Nothing was pushed; `main` still points at `c26e9cbfdd`. Fast-forward when ready:
  `git merge --ff-only sync/upstream-2026-11-30`.
