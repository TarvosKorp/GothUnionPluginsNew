# zMirrorWorld

Gothic II: Night of the Raven mirror-world mode, migrated from the legacy zMirrorWorld V1.7.6 implementation to the Union Framework.

## Features

- Horizontal mirroring of the rendered 3D world.
- Native Direct3D 7 GPU flip backend and GD3D11 Direct3D 11 scene-flip backend, selected automatically.
- Mirrored map page and marker rendering.
- Mirrored world-space labels, debug overlays, waypoint labels and waypoint grid.
- Horizontal inversion of mouse movement and left/right movement/action input, with native direction retained while focusing lockable objects.
- A Union menu setting that controls the mirror mode.

## Configuration

The setting is stored as `[zMirrorWorld]` / `Mirror=0|1` in the Union configuration and is exposed through the Union menu. The default is off.

## Build support

This migration intentionally supports **G2A only**. G1 and M2 are not enabled; the G1 implementation will be considered separately after the G2A port is tested in the new builder.

No additional game resources are required.
