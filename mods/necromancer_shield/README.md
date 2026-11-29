# Necromancer Shield

A named mod (devdocs/NAMED_MODS.md) that gives the Necromancer and its promotion, the Lich, a Basic (`B`) cap in the
Shield skill, by overriding one cell of `engine/data_tables/class_skills.txt`. Without it both classes read `-`, so
they can neither learn Shield from a trainer nor equip a shield, since equipment whose skill group names a skill
refuses to go on without it.

Nothing in the base tables changes: this is a cell override the game composes at its start.

- Install: copy the folder into a `mods` folder (the game's working directory for a development run, the installation
  folder for a release) and list it in `mods/enabled.yml`:

  ```yaml
  format: 1
  enabled: [necromancer_shield]
  ```

- Or, in the console: `mods enable necromancer_shield` (takes effect at the next start), `mods` to see the state.
- Change the cap by editing `tables/class_skills.txt.override.txt`: `B`, `E`, `M` or `G` (Cleric, for reference, is `M`).
- `mods/enabled.yml` is not tracked here: the switch list belongs to the player.
