# zDynaMap

Union Framework port of the legacy zDynaMap plugin.

## Features

- Smooth, continuously rotated player marker on the map.
- Movement remains available while the map is open.
- Horizontal mouse movement turns the player while viewing the map.
- Optional map and page transparency while movement keys are held.
- Configurable transparency level through the zUnionMenu settings entry.

## Engines

- Gothic I Classic (G1)
- Gothic II Night of the Raven (G2A)
- M2 combined build (G1 + G2A)

## Dependencies

The Daedalus menu file declares `After = zUnionMenu.d` and uses the localization helper supplied by zUnionMenu. Keep zUnionMenu available in the game's Union installation.

## Porting notes

Hooks use `SIGNATURE_OF` against the pinned Gothic API declarations. Map-document detection uses the declared class hierarchy rather than engine-specific vtable addresses. Renderer dimensions come from `zCRenderer::vid_xdim` and `vid_ydim`.
