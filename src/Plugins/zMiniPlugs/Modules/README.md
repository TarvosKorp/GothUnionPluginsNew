# zMiniPlugs modules

Feature code is split into `.inl` files and included by the plugin's main `Plugin.ipp`. These files are intentionally not compiled as independent translation units: they share plugin state and are compiled once in the engine-specific context created for G1, G2A, or both in M2.

Current modules:

- `Shared.inl`
- `ImmortalOff.inl`
- `DelayedRoutines.inl`
- `Resurrect_G1.inl`
- `Resurrect_G2A.inl`
- `MarvinKeys.inl`
- `ConsoleCommands.inl`
- `Lifecycle.inl`

The old repository remains the behavioral reference. Do not remove or modify its working branch as part of this migration. Compilation and in-game validation are still pending.
