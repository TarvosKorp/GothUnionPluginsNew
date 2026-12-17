# Changelog

## Unreleased
- Added the G2A-only `zFirstPerson` Union Framework port, retaining the native first-person camera, body/head rendering, mouse look, dialogue camera, and configuration menu.
- Added the G2A-only `zMirrorWorld` Union Framework port, preserving the legacy V1.7.6 rendering and input-mirroring behavior.
- Migrated Gothic engine hooks to signature-based Union Framework hooks; retained direct Direct3D hooks only for the GD3D11 backend.
- Fixed a critical gothic-api dependency bug that caused crashes in multiplayer builds due to improper registry handling.
- Added the Union Framework port of `zDynaMap` for G1, G2A, and M2 builds.
- Added `zDynaMap` to the manual plugin workflow and documented its `zUnionMenu.d` dependency.
