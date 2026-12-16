# zMiniPlugs — Union Framework port

The plugin is organized as one `.ipp` entry point and focused `.inl` modules. The working legacy Union SDK implementation remains untouched in [GothUnionPlugins, branch zMiniPlugs](https://github.com/TarvosKorp/GothUnionPlugins/tree/zMiniPlugs).

## Modules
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
Legacy `CInvoke` hooks and Union SDK callbacks have been replaced with Framework `Union::CreateHook` registrations and engine-specific `SIGNATURE_OF` lookups. The key helpers use the Gothic API input object. Engine-specific behavior is selected by API compile definitions (`__G1` / `__G2A`).

## Build outputs
The manual workflow can produce individual G1/G2A DLLs or a combined M2 DLL. Its optional All-cpp export expands the `.ipp` entry and all local `.inl` modules into engine-specific, self-contained source files. The optional VDF mode packages the plugin and runtime dependencies into a complete volume.
