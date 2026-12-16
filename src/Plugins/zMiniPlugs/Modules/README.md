# zMiniPlugs modules

Feature code is split into `.inl` files and included by the plugin's main `Plugin.ipp`. The `.inl` files are intentionally not compiled as independent translation units: they share plugin state and are compiled once in the engine-specific context created for G1, G2A, or both in M2.

Planned feature modules:

- `ImmortalOff.inl`
- `ConsoleCommands.inl`
- `MarvinKeys.inl`
- `Resurrect_G1.inl`
- `Resurrect_G2A.inl`
- `Lifecycle.inl`

The feature implementations are being ported from the legacy Union SDK code. Each module will be moved only after its Framework hook/API usage has been checked; the old repository remains the working reference during this process.
