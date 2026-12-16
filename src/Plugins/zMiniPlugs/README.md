# zMiniPlugs — Framework port

This directory is the first plugin being migrated from the legacy Union SDK builder.

## Intended module boundaries

The plugin is deliberately kept as one engine-specific `.ipp` translation unit. Feature implementations will be separated into focused `.inl` files and included from `Plugin.ipp`. This preserves shared internal state and avoids unnecessary cross-translation-unit plumbing while keeping each feature independently editable.

Planned modules:

- `ImmortalOff.inl` — remove/restore the NPC immortality flag, including save/load handling.
- `ConsoleCommands.inl` — custom console commands and autocomplete.
- `MarvinKeys.inl` — optional Marvin-mode key handling.
- `Resurrect_G1.inl` — Gothic 1-specific resurrection behavior.
- `Resurrect_G2A.inl` — Gothic II: Night of the Raven resurrection behavior.
- `Lifecycle.inl` — plugin lifecycle and engine hooks.

## Migration status

This is only the build-system scaffold. The feature code has not yet been ported to Union Framework APIs. The original, working G1/G2A implementation remains in the legacy `GothUnionPlugins` repository on branch `zMiniPlugs` and is the behavioral reference for the port.

Do not treat this scaffold DLL as a functional replacement for the legacy plugin.
