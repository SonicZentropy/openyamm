# Dark Elf Mind Magic

A named mod (devdocs/NAMED_MODS.md) that gives the Dark Elf and its promotion, the Patriarch, a Master (`M`) cap in
Mind Magic, by overriding two cells of `engine/data_tables/class_skills.txt`. Without it both classes read `-`, so
neither can open the Mind page at all.

This matters because MAW's **Meditation spell is Mind Magic** (spell 56, formerly Telepathy, renamed in
`rulesets/maw/data/texts.yml`). A Dark Elf can learn the *Meditation skill* from a trainer, but casting the spell needs
Mind Magic, which is why only a Cleric could cast it.

Nothing in the base table changes: this is a cell override the game composes at its start.

- Install: copy the folder into a `mods` folder (the game's working directory for a development run, the installation
  folder for a release) and list it in `mods/enabled.yml`:

  ```yaml
  format: 1
  enabled: [dark_elf_mind_magic]
  ```

- Or, in the console: `mods enable dark_elf_mind_magic` (takes effect at the next start), `mods` to see the state.
- Change a cap by editing `tables/class_skills.txt.override.txt`: `B`, `E`, `M` or `G`.
- `mods/enabled.yml` is not tracked here: the switch list belongs to the player.
