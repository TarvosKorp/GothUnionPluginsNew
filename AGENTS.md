# Agent instructions

## Project boundaries
- This repository is the new Union Framework/CMake migration workspace.
- The legacy repository `TarvosKorp/GothUnionPlugins` must remain untouched.
- Migrated plugins: `zMiniPlugs`, `zDynaMap`, `zUnBonusTrain`, `zWounded`, `zMirrorWorld`, and `zFirstPerson`. Add further plugins only when explicitly requested.
- Preserve the target matrix: G1, G2A, and M2 (one DLL built for G1 + G2A). Do not add G1A or G2 Classic.

## API and dependencies
- The exact Union Framework and Gothic API sources are Git submodules under `dependencies/union/union-api`, `dependencies/union/gothic-api`, and `dependencies/intrusive_ptr`.
- Before changing hooks, class methods, signatures, or engine-specific behavior, inspect the pinned submodule sources. Do not guess signatures from the legacy Union SDK.
- Do not copy the old Union SDK headers into this repository. Do not edit submodule contents or advance their revisions as part of ordinary plugin work.
- Prefer `Union::CreateHook` with `SIGNATURE_OF(...)` when exposed. Use the exact `HOOKSPACE(<Gothic namespace>, condition)` setup from the pinned Framework template. Do not invent HookSpace constructors or embed `Names.txt` as DLL resources.

## Plugin architecture
- Each plugin has its own directory under `src/Plugins/<PluginName>/`, one `.ipp` entry file, and a `Plugin.cmake` declaring `PLUGIN_SUPPORTED_ENGINES` (`G1`, `G2A`, or both).
- CMake must validate the selected profile against that metadata. M2 is allowed only when both G1 and G2A are declared.
- Split features into focused `.inl` modules included by that plugin's `.ipp`. Keep local module includes relative to the including file.
- Keep engine-specific behavior explicit with `ENGINE` / `GOTHIC_NAMESPACE` where necessary.
- Keep plugin sidecar files (`.d` and `.ini`) inside the plugin directory. `Plugin.d` is exported as `<PluginName>.d`; `Plugin_Game.d` is exported as `<PluginName>_Game.d`. Both must be included in loose artifacts and VDF packages.
- Keep each plugin's game assets exclusively in its own optional `Resources/` directory. Preserve the game-relative staging roots there, e.g. `Resources/_Work/DATA/...` and `Resources/System/...`. Do not put plugin assets in a shared repository-level resource folder.
- With VDF enabled, CMake stages only the selected plugin's `Resources/` contents beside `build.vm`. Without VDF, the workflow copies the complete `Resources/` contents into the ZIP artifact root, preserving paths. Missing or empty resource directories must produce no empty resource folders.

## zMiniPlugs migration
- Use the legacy `zMiniPlugs` branch as the behavioral reference.
- Preserve existing behavior unless a change is required by the Framework API or explicitly requested.
- Keep ImmortalOff, ConsoleAdds, Marvin keys, and G1/G2A-specific resurrection logic separated.
- Do not call the migration complete until G1, G2A, and M2 have been built and manually tested.

## Build and workflow
- GitHub Actions is manual-only. Do not add automatic build triggers or run builds merely to create extra Actions history.
- Available targets are G1, G2A, and M2.
- `All-cpp` is enabled by default and exports flattened, engine-specific source files; M2 exports both G1 and G2A files.
- `VDF` is disabled by default. When enabled, the artifact contains the complete VDF instead of loose DLL and sidecar files. The volume includes the plugin DLL, UnionAPI.dll, plugin Daedalus/config files, and only the selected plugin's `Resources/_Work` and `Resources/System` files.
- Without VDF, the artifact contains the plugin DLL, any root-level plugin `.d` / `.ini` sidecar files, the selected plugin's resource contents copied to the artifact root with paths preserved, and optional exported C++ source files.
- Keep Union API dynamically linked. The installed runtime supplies `UnionAPI.dll`; VDF packaging includes it in `System/Autorun`.


## zWounded migration
- Keep all animation assets exclusively under `src/Plugins/zWounded/Resources/`.
- This plugin supports G1, G2A, and M2; preserve its independent resource staging and loose-artifact layout.

## zMirrorWorld migration
- Use the legacy `zMirrorWorld` branch in `TarvosKorp/GothUnionPlugins` as the G2A behavioral reference.
- This migration is G2A-only. Do not enable G1 or M2 until a separate G1 port is explicitly requested and tested.
- Preserve the V1.7.6 renderer behavior, including the native D3D7 and GD3D11 paths, map rendering, labels, debug overlays, waypoint grid, and input mirroring.
- Resolve Gothic engine hooks through `Union::CreateHook` and `SIGNATURE_OF` against the pinned API classes wherever available. Do not retain hardcoded G2A function addresses or caller-address filters.
- Direct Direct3D interface/vtable hooks remain limited to the D3D11 backend, where no Gothic engine method signature exists.

## zFirstPerson migration
- Use the latest `zFirstPerson` branch in `TarvosKorp/GothUnionPlugins` as the G2A behavioral reference.
- This migration is G2A-only. Do not enable G1 or M2 until a separate G1 port is explicitly requested.
- Preserve the native `CAMMODFIRSTPERSON` / `CAMMODNORMAL` switching, head camera positioning, visible body, head and head-attachment hiding, soft-skin head-subtree culling, mouse look, dialogue camera behavior, FOV/near-clip options, and runtime monitor.
- Convert engine hooks to `Union::CreateHook` with `SIGNATURE_OF(&Class::Method)` using the pinned Gothic API. Do not retain `CInvoke`, raw G2A function addresses, vtable slot indices, or hardcoded document vtable comparisons.
- Preserve the legacy `zFirtsPerson` Gothic.ini section for existing user settings while correcting the visible Daedalus menu namespace/name to `zFirstPerson`.
- Do not call the migration complete until G2A builds and is manually tested.

## zUnBonusTrain migration
- Use the legacy `zUnBonusTrain` branch in `TarvosKorp/GothUnionPlugins` as the behavioral reference.
- This plugin is G2A-only; reject G1 and M2 through `Plugin.cmake` metadata and the common CMake compatibility check.
- Preserve the options, Daedalus externals, BIT console commands, character-menu values, and Daedalus settings menu.

## zDynaMap migration
- Use the legacy `zDynaMap` branch in `TarvosKorp/GothUnionPlugins` as the behavioral reference.
- Preserve the smooth marker, movement unlock, mouse turning, and configurable map fade.
- Use the pinned Gothic API class signatures with `SIGNATURE_OF`; do not reintroduce raw engine addresses or vtable comparisons.
- Keep the Daedalus settings menu in `src/Plugins/zDynaMap/Plugin.d`; it depends on `zUnionMenu.d`.
- Do not call the migration complete until G1, G2A, and M2 have been built and manually tested.


## Branching policy
- All plugin migrations and fixes are committed directly to `main`.
- Do not create plugin-specific or feature branches in this repository.
