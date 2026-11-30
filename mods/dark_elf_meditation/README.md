# Dark Elf Meditation

A named mod (devdocs/NAMED_MODS.md) that lets the Dark Elf and its promotion, the Patriarch, reach Grandmaster (`G`)
in Meditation, by overriding two cells of `engine/data_tables/class_skills.txt`. Without it a Dark Elf starts at Expert
(`E`) and a Patriarch was capped at Master (`M`), so no Dark Elf could ever take Meditation past Master.

Nothing in the base table changes: this is a cell override the game composes at its start.

- Install: copy the folder into a `mods` folder (the game's working directory for a development run, the installation
  folder for a release) and list it in `mods/enabled.yml`:

  ```yaml
  format: 1
  enabled: [dark_elf_meditation]
  ```

- Or, in the console: `mods enable dark_elf_meditation` (takes effect at the next start), `mods` to see the state.
- Change a cap by editing `tables/class_skills.txt.override.txt`: `B`, `E`, `M` or `G`.
- `mods/enabled.yml` is not tracked here: the switch list belongs to the player.
