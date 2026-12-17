# zFirstPerson

Gothic II: Night of the Raven native first-person camera, migrated from the latest legacy `zFirstPerson` G2A implementation to the Union Framework.

## Features

- Uses the native `CAMMODFIRSTPERSON` camera mode and restores `CAMMODNORMAL` when disabled.
- Positions the camera at the player's head with configurable height, forward offset, neck compensation, and horizontal FOV.
- Keeps the player's body visible while hiding the head and its attached visuals.
- Removes head-subtree triangles from the native G2A soft-skin render pass.
- Supports mouse pitch, free look, look-back, combat/movement-aware yaw, and a dedicated dialogue camera.
- Configurable near clipping plane, body-turn influence, and mob-interaction rotation bone.
- Optional runtime state monitor toggled with Home.

## Configuration

The settings menu is registered under `zFirstPerson`. The C++ configuration reader intentionally retains the legacy Gothic.ini section `[zFirtsPerson]` so existing settings from the previous plugin version remain usable.

The plugin is enabled by default. Disabling it switches the camera back to the native normal mode.

## Build support

This migration intentionally supports **G2A only**. G1 and M2 are not enabled; the G1 port will be handled separately after the G2A implementation is tested in the new builder.
