# GothUnionPluginsNew

A new Union Framework-based build system for the Gothic plugins.

The legacy [GothUnionPlugins](https://github.com/TarvosKorp/GothUnionPlugins) repository remains unchanged and continues to hold the working Union SDK projects. This repository is the separate migration workspace.

## Current scope

- **G1** — Gothic I Classic
- **G2A** — Gothic II: Night of the Raven
- **M2** — one DLL built for both G1 and G2A

G1 and G2A are available as individual development builds. M2 is the combined release target. G1A and G2 Classic are intentionally not part of the target matrix.

The first migration target is `zMiniPlugs`. Its feature set has now been moved into modular Framework source; compilation and in-game validation are still pending. Other plugins will be added only after the common build base and this modular plugin have been established.

## Dependencies

The project uses Git submodules for Union API, Gothic API, and intrusive_ptr. During CMake configuration, the selected engines' Gothic API `Names.txt` files are converted into Union signature tables and embedded in the plugin DLL. No loose signature files are required in the game directory or build artifact.

Clone the repository with its dependencies:

```bash
git clone --recursive https://github.com/TarvosKorp/GothUnionPluginsNew.git
```

If the repository has already been cloned without submodules:

```bash
git submodule update --init --recursive
```

The submodule revisions are pinned in the repository. Do not replace them with floating branch references.

## Local build on Windows

Requirements:

- Visual Studio 2022 with the Desktop development with C++ workload
- CMake 3.26 or newer
- Ninja
- Git
- Windows PowerShell (5.1 or PowerShell 7; used to generate embedded hook signatures)

Open the repository folder in Visual Studio or use a Developer PowerShell from the repository root.

Choose the plugin and target engine with CMake:

```powershell
# Gothic I Classic
cmake . --preset G1-Release -DPLUGIN=zMiniPlugs
cmake --build --preset G1-Release

# Gothic II: Night of the Raven
cmake . --preset G2A-Release -DPLUGIN=zMiniPlugs
cmake --build --preset G2A-Release

# Combined G1 + G2A DLL
cmake . --preset M2-Release -DPLUGIN=zMiniPlugs
cmake --build --preset M2-Release
```

For a Debug build, use the corresponding `*-Debug` preset.

CMake stores each configuration separately under `out/build/<preset>`, so changing the selected engine does not reuse another engine's build directory.

## GitHub Actions

Open **Actions → Build Plugin → Run workflow**.

Select:

- Plugin: currently `zMiniPlugs`
- Target engine: `G1`, `G2A`, or `M2`

The workflow checks out all submodules, builds only the selected plugin for the selected target, and uploads the plugin DLL together with any `.d` and `.ini` files found in that plugin's directory.

The workflow is manual-only. It does not build every plugin on each push. The plugin DLL links dynamically to Union API, so the target Gothic installation must already have the Union Framework runtime (`UnionAPI.dll`). The artifact intentionally contains only the plugin DLL and any plugin `.d` / `.ini` sidecar files.

## Plugin source layout

Each plugin lives in its own directory under `src/Plugins/`.

A plugin has one main `.ipp` entry. CMake generates a single `.cpp` that includes it in ordered G1 and G2A HookSpaces (only the selected engines are active). This is important because Union Framework keeps the active HookSpace/signature context globally during static hook registration. Feature implementations are split into `.inl` modules included by the entry file, so they share state within each engine namespace without introducing extra translation units.

Current plugin:

```text
src/
  Plugins/
    zMiniPlugs/
      Plugin.ipp
      README.md
      Modules/
```

The zMiniPlugs directory currently contains the migration scaffold and module plan. Its working feature implementation remains in the legacy repository until each feature is ported to the Framework API and tested.
