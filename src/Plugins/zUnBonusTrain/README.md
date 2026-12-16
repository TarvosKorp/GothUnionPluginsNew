# zUnBonusTrain — Union Framework port

Gothic II: Night of the Raven only. The plugin keeps the original independent-training options, Daedalus externals, BIT console commands, and character-menu display.

## Modules
- `Shared.inl` — shared state and output helpers.
- `Options.inl` — persistent settings and menu change handlers.
- `ConsoleCommands.inl` — `BIT GetCharacterValues` and `BIT SetRealCharacterValue`.
- `CharacterMenu.inl` — trained/effective values in the character status menu.
- `Externals.inl` — Daedalus external functions.
- `Lifecycle.inl` — Framework game hooks.

The supported-engine declaration is in `Plugin.cmake`. CMake rejects G1 and M2 profiles for this plugin; only G2A is valid.
