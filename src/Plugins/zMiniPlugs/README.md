# zMiniPlugs — Framework port

This is the first plugin migrated from the legacy Union SDK builder. The old working implementation remains untouched in [GothUnionPlugins, branch zMiniPlugs](https://github.com/TarvosKorp/GothUnionPlugins/tree/zMiniPlugs).

## Module layout

The plugin is one engine-specific `.ipp` translation unit. Feature implementations are split into focused `.inl` modules included by `Plugin.ipp`. They share state within that translation unit, while CMake generates separate engine-specific units for G1 and G2A in an M2 build.

Current modules:

- `Shared.inl` — shared state, logging, screen messages, and key helpers.
- `ImmortalOff.inl` — removal/restoration of the NPC immortality flag.
- `DelayedRoutines.inl` — wait for NPC stand-up animation before restarting daily routine.
- `Resurrect_G1.inl` — Gothic I-specific resurrection using `ZS_Unconscious` and XP protection.
- `Resurrect_G2A.inl` — Gothic II: Night of the Raven resurrection path.
- `MarvinKeys.inl` — Marvin-mode hotkeys and delayed control handling.
- `ConsoleCommands.inl` — custom console commands, autocomplete, and the G1 status-screen hook.
- `Lifecycle.inl` — game, save/load, and level-change hooks.
- `Plugin.d` — original Daedalus settings menu.

## Framework adaptation

Legacy `CInvoke` hooks and Union SDK application callbacks have been replaced with Union Framework `Union::CreateHook` registrations and engine-specific `SIGNATURE_OF` lookups. The key helpers use the Gothic API input object. Engine-specific behavior is selected by the API compile definitions (`__G1` / `__G2A`).

## Migration status

The feature logic has been moved into the modular Framework source. It has not yet been compiled or tested in-game. Treat the legacy branch as the known-working reference until G1, G2A, and M2 builds have been validated.
