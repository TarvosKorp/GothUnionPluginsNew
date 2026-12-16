# Agent instructions

## Project boundaries

- This repository is the new Union Framework/CMake migration workspace.
- The legacy repository `TarvosKorp/GothUnionPlugins` must remain untouched.
- The only plugin currently in scope is `zMiniPlugs`. Do not migrate other plugins unless explicitly requested.
- Preserve the target matrix: G1, G2A, and M2 (one DLL for G1 + G2A). Do not add G1A or G2 Classic.

## API and dependencies

- The exact Union Framework and Gothic API sources are Git submodules under:
  - `dependencies/union/union-api`
  - `dependencies/union/gothic-api`
  - `dependencies/intrusive_ptr`
- Before changing hooks, class methods, signatures, or engine-specific behavior, inspect the pinned submodule sources. Do not guess signatures from the legacy Union SDK.
- Do not copy the old Union SDK headers into this repository. They are a different API and can conflict with Framework headers.
- Do not edit submodule contents or advance their revisions as part of ordinary plugin work.
- Prefer `Union::CreateHook` with `SIGNATURE_OF(...)` when the Framework/Gothic API exposes the method. Signature lookup must use the matching engine HookSpace configured with `HOOKSPACE_WITH_SG_RC`; a plain `HOOKSPACE` does not load a signature table. CMake generates the tables from the pinned Gothic API `Names.txt` files and embeds them in the plugin DLL. Avoid hardcoded engine addresses unless no supported API signature exists and the reason is documented.

## Plugin architecture

- Each plugin has its own directory under `src/Plugins/<PluginName>/`.
- Each plugin has one `.ipp` entry file. CMake generates one `.cpp` that includes that entry in ordered G1 and G2A HookSpaces, so an M2 DLL initializes each engine's signature context before creating that engine's hooks.
- Split features into focused `.inl` modules included by that plugin's `.ipp`. The G1 and G2A namespaces are instantiated sequentially in the same generated translation unit; modules may share state within each engine namespace.
- Keep engine-specific behavior explicit with `ENGINE` / `GOTHIC_NAMESPACE` where necessary.
- Keep plugin sidecar files (`.d` and `.ini`) inside the plugin directory so CMake and GitHub Actions can collect them.

## zMiniPlugs migration

- Use the legacy `zMiniPlugs` branch as the behavioral reference.
- Preserve existing behavior unless a change is required by the Framework API or explicitly requested.
- Keep the features separated: ImmortalOff, ConsoleAdds, Marvin keys, and the G1/G2A-specific resurrection logic.
- Do not call the migration complete until G1, G2A, and M2 have been built and manually tested.

## Build and workflow

- GitHub Actions is the build system; the workflow is manual-only.
- Available build targets are G1, G2A, and M2.
- Do not add automatic build triggers or run builds merely to create extra Actions history. Build only when explicitly requested.
- The normal artifact contains only the plugin DLL and any plugin `.d` / `.ini` files.
- Keep Union API dynamically linked. The installed Union Framework runtime supplies `UnionAPI.dll`.
