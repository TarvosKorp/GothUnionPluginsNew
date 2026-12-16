// zOptions callbacks and persistent plugin settings.

static int Change_DynaMap(zCOptionEntry& entry) {
    const bool enabled = entry.varValueTemp.ToInt() != 0;
    if (enabled == g_pluginEnabled)
        return 0;

    g_pluginEnabled = enabled;
    ResetSmoothArrow();

    if (g_mapView) {
        if (!g_pluginEnabled) {
            g_mapView->ViewArrow.SetTextureAlpha(255);
        } else {
            g_mapOpenedAt = GetTickCount();
        }
    }

    return 0;
}

static int Change_DynaMapAlpha(zCOptionEntry& entry) {
    g_mapAlphaEnabled = entry.varValueTemp.ToInt() != 0;
    return 0;
}

static int Change_DynaMapTransparency(zCOptionEntry& entry) {
    float sliderValue = static_cast<float>(atof(entry.varValueTemp.ToChar()));
    if (sliderValue < 0.0f) sliderValue = 0.0f;
    if (sliderValue > 1.0f) sliderValue = 1.0f;

    const int step = static_cast<int>(sliderValue * 12.0f + 0.5f);
    g_mapTransparency = 20 + step * 5;
    return 0;
}

static void InitializeMapOptions() {
    if (!zoptions)
        return;

    zoptions->InsertChangeHandler("zDynaMap", "DynaMap", Change_DynaMap);
    zoptions->InsertChangeHandler("zDynaMap", "DynaMapAlpha", Change_DynaMapAlpha);
    zoptions->InsertChangeHandler("zDynaMap", "DynaMapTransparency", Change_DynaMapTransparency);

    g_pluginEnabled = zoptions->ReadInt("zDynaMap", "DynaMap", 1) != 0;
    g_mapAlphaEnabled = zoptions->ReadInt("zDynaMap", "DynaMapAlpha", 1) != 0;

    float sliderValue = zoptions->ReadReal("zDynaMap", "DynaMapTransparency", 0.5f);
    // Migrate old 0-100 values to Gothic's native normalized 0.0-1.0 range.
    if (sliderValue > 1.0f)
        sliderValue /= 100.0f;
    if (sliderValue < 0.0f)
        sliderValue = 0.0f;
    if (sliderValue > 1.0f)
        sliderValue = 1.0f;

    zoptions->WriteReal("zDynaMap", "DynaMapTransparency", sliderValue, false);
    const int step = static_cast<int>(sliderValue * 12.0f + 0.5f);
    g_mapTransparency = 20 + step * 5;
}
