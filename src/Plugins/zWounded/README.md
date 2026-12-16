# zWounded

Automatically applies the `HUMANS_WOUNDED.MDS` animation overlay to humanoid NPCs whose current health is at or below 9% of maximum health. The overlay is removed once health rises above 9%.

The plugin supports Gothic I Classic (G1), Gothic II: Night of the Raven (G2A), and the combined M2 build. The only setting is `Enabled`, exposed in the Union menu.

## Resources

The source MDS and its compiled animation files are stored in this plugin's `Resources/_Work/DATA/ANIMS` directory. With **VDF = true**, they are included in the plugin's VDF. With **VDF = false**, the `_Work` directory is copied intact into the root of the ZIP artifact alongside the DLL and sidecar files.
