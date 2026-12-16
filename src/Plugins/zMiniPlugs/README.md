# zMiniPlugs — Framework port

This is the first plugin being migrated from the legacy Union SDK builder. The old working implementation remains untouched in [GothUnionPlugins, branch zMiniPlugs](https://github.com/TarvosKorp/GothUnionPlugins/tree/zMiniPlugs).

## Module layout

The plugin is one engine-specific `.ipp` translation unit. Its feature implementations are split into focused `.inl` modules included by `Plugin.ipp`. This keeps modules independently editable while allowing them to share plugin state without unnecessary cross-translation-unit plumbing.

Current files:

- `Modules/Shared.inl` — shared state and logging helper.
- `Modules/ImmortalOff.inl` — removal/restoration of the NPC immortality flag.
- `Modules/Lifecycle.inl` — engine lifecycle, save/load, and level-change hooks.
- `Plugin.d` — original Daedalus settings menu.

Planned feature modules:

- `ConsoleCommands.inl` — custom console commands and autocomplete.
- `MarvinKeys.inl` — optional Marvin-mode key handling.
- `Resurrect_G1.inl` — Gothic 1-specific resurrection behavior.
- `Resurrect_G2A.inl` — Gothic II: Night of the Raven resurrection behavior.

## Migration status

`ImmortalOff` is the first feature ported to Union Framework hooks. The remaining ConsoleAdds/Marvin and resurrection features are not yet migrated. The port has not yet been compiled or tested in-game; the legacy branch remains the working reference until the new version is validated.
