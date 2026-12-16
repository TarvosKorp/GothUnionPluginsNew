# zMiniPlugs — Framework port

This is the first plugin migrated from the legacy Union SDK builder. The old working implementation remains untouched in [GothUnionPlugins, branch zMiniPlugs](https://github.com/TarvosKorp/GothUnionPlugins/tree/zMiniPlugs).

## Module layout

The plugin has one `.ipp` entry. CMake generates one `.cpp` that includes it first in the G1 namespace and then in the G2A namespace when building M2. Each engine's HookSpace and embedded signature table are therefore activated immediately before that engine's hooks are registered. Feature implementations are split into focused `.inl` modules included by `Plugin.ipp`.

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

The feature logic has been moved into the modular Framework source. Its G1/G2A hook contexts and signature tables are now generated and embedded by CMake. It has not yet been compiled or tested in-game. Treat the legacy branch as the known-working reference until G1, G2A, and M2 builds have been validated.
