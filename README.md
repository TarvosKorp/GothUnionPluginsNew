# GothUnionPluginsNew

A new Union Framework-based build system for the Gothic plugins. The legacy [GothUnionPlugins](https://github.com/TarvosKorp/GothUnionPlugins) repository remains unchanged.

## Current targets
- **G1** — Gothic I Classic
- **G2A** — Gothic II: Night of the Raven
- **M2** — one DLL built for both G1 and G2A

Six plugins are currently migrated: `zMiniPlugs`, `zDynaMap`, `zUnBonusTrain`, `zWounded`, `zMirrorWorld`, and `zFirstPerson`. `zDynaMap` adds a smooth live map marker, movement while viewing the map, mouse turning, and configurable map fading. `zUnBonusTrain` and `zMirrorWorld` are G2A-only. `zWounded` applies a wounded animation overlay to humanoid NPCs at 9% health or lower. `zMirrorWorld` mirrors the Gothic II: Night of the Raven world rendering. `zFirstPerson` adds a configurable native first-person camera for G2A. G1A and G2 Classic are intentionally not supported.

Each plugin declares its supported engines in `src/Plugins/<PluginName>/Plugin.cmake`. CMake validates the selected build profile during configuration: G1-only and G2A-only plugins cannot be built as M2, and unsupported workflow selections stop before compilation.

| Plugin | G1 | G2A | M2 |
| --- | :---: | :---: | :---: |
| `zMiniPlugs` | Yes | Yes | Yes |
| `zDynaMap` | Yes | Yes | Yes |
| `zUnBonusTrain` | — | Yes | — |
| `zWounded` | Yes | Yes | Yes |
| `zMirrorWorld` | — | Yes | — |
| `zFirstPerson` | — | Yes | — |

## Dependencies
The project uses pinned Git submodules for Union API, Gothic API, and intrusive_ptr. Signature lookup follows the Framework HookSpace setup; Gothic `Names.txt` exports are not embedded as DLL resources.

Clone recursively:
```bash
git clone --recursive https://github.com/TarvosKorp/GothUnionPluginsNew.git
```
For an existing clone:
```bash
git submodule update --init --recursive
```

## GitHub Actions
Open **Actions → Build Plugin → Run workflow** and select:
- **Plugin** — `zMiniPlugs`, `zDynaMap`, `zUnBonusTrain`, `zWounded`, `zMirrorWorld`, or `zFirstPerson`
- **Target engine** — `G1`, `G2A`, or `M2`
- **All-cpp** — enabled by default; exports complete flattened C++ source files for analysis
- **VDF** — disabled by default; creates a complete VDF package instead of separate DLL and sidecar files

### All-cpp source export
When enabled, source files are placed in the artifact root:
| Target | Exported files |
| --- | --- |
| G1 | `<PluginName>_G1.cpp` |
| G2A | `<PluginName>_G2A.cpp` |
| M2 | `<PluginName>_G1.cpp` and `<PluginName>_G2A.cpp` |

The exporter expands the plugin's `.ipp` entry and all local `.inl` modules into each source file, so the complete implementation can be reviewed without collecting separate modules.

### VDF package
When **VDF** is enabled, the artifact contains an engine-specific VDF: `<PluginName>_G1.vdf` for G1, `<PluginName>_G2A.vdf` for G2A, and `<PluginName>.vdf` for M2. It replaces the loose DLL, `.d`, or `.ini` sidecar files. It is built with the Patrix template's GothicVDFS workflow and includes:
- Plugin DLL in `System/Autorun`
- `UnionAPI.dll` in `System/Autorun`
- Plugin `.d` injection scripts in `System/Autorun`, if present
- Plugin `.ini` configuration in `System`, if present
- Additional files from the selected plugin's `Resources/_Work` and `Resources/System` directories, when present

All-cpp source files remain separate in the artifact root and are never packed into the VDF. Plugin resources are included in the VDF automatically when VDF packaging is selected.

When VDF is disabled, the artifact contains the engine-named DLL, root-level plugin `.d` / `.ini` sidecar files, and the complete contents of the selected plugin's `Resources` directory copied to the ZIP artifact root with its directory structure preserved. For example, `Resources/_Work/DATA/ANIMS` becomes `_Work/DATA/ANIMS` in the archive. Plugins without resource files produce no resource directories. The workflow is manual-only.

## Local build
Requirements: Visual Studio 2022 with Desktop development with C++, CMake 3.26+, Ninja, and Git.

```powershell
cmake . --preset G1-Release -DPLUGIN=zMiniPlugs
cmake --build --preset G1-Release

cmake . --preset G2A-Release -DPLUGIN=zMiniPlugs
cmake --build --preset G2A-Release

cmake . --preset M2-Release -DPLUGIN=zMiniPlugs
cmake --build --preset M2-Release

cmake . --preset G2A-Release -DPLUGIN=zDynaMap
cmake --build --preset G2A-Release

cmake . --preset G2A-Release -DPLUGIN=zUnBonusTrain
cmake --build --preset G2A-Release

cmake . --preset G1-Release -DPLUGIN=zWounded
cmake --build --preset G1-Release

cmake . --preset G2A-Release -DPLUGIN=zWounded
cmake --build --preset G2A-Release

cmake . --preset M2-Release -DPLUGIN=zWounded
cmake --build --preset M2-Release

cmake . --preset G2A-Release -DPLUGIN=zMirrorWorld
cmake --build --preset G2A-Release

cmake . --preset G2A-Release -DPLUGIN=zFirstPerson
cmake --build --preset G2A-Release
```

Enable local VDF generation with `-DGENERATE_VDF=ON`. The resulting volume is placed in `out/build/<preset>/vdf/`.

## Source and VDF layout
Each plugin lives under `src/Plugins/`. CMake generates the translation unit used for compilation; the optional All-cpp exporter creates a flattened source copy for inspection.

Keep game assets inside the owning plugin: `src/Plugins/<PluginName>/Resources/_Work/` or `Resources/System/`. With VDF enabled, CMake stages only the selected plugin's resource files beside `build.vm` before packaging. Without VDF, those same resource paths are copied into the ZIP artifact root. A plugin with no resource files needs no `Resources` directory.
