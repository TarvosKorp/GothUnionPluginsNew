# Changelog

## Unreleased
- Added the G2A-only `zMirrorWorld` Union Framework port, preserving the legacy V1.7.6 rendering and input-mirroring behavior.
- Migrated Gothic engine hooks to signature-based Union Framework hooks; retained direct Direct3D hooks only for the GD3D11 backend.

- Fixed critical bug in gothic-api dependency (crashes on MP builds caused by improper registries handling)

## Unreleased
- Added the Union Framework port of `zDynaMap` for G1, G2A, and M2 builds.
- Added `zDynaMap` to the manual plugin workflow and documented its `zUnionMenu.d` dependency.
