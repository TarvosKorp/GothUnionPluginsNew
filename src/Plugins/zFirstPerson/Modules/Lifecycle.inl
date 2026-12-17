void Game_Entry() {}
void Game_Init() {
    g_nativeFirstPersonActive = false;
    OpenMonitorLog();

    zCOption* options = zoptions;
    if (!options)
        return;

    options->InsertChangeHandler("zFirtsPerson", "Enabled", Change_Enabled);
    options->InsertChangeHandler("zFirtsPerson", "kCameraHeightOffset", Change_CameraHeightOffset);
    options->InsertChangeHandler("zFirtsPerson", "kNeckForwardMaximum", Change_NeckForwardMaximum);
    options->InsertChangeHandler("zFirtsPerson", "kCameraForwardOffset", Change_CameraForwardOffset);
    options->InsertChangeHandler("zFirtsPerson", "kHorizontalFovDegrees", Change_HorizontalFovDegrees);
    options->InsertChangeHandler("zFirtsPerson", "kNearClipZ", Change_NearClipZ);
    options->InsertChangeHandler("zFirtsPerson", "XBipRotation", Change_XBipRotation);
    options->InsertChangeHandler("zFirtsPerson", "XRotationMobParent", Change_XRotationMobParent);

    g_fpLate = options->ReadInt("zFirtsPerson", "FPLateCamera", 1) != 0;
    g_fpCullHeadSubtree = options->ReadInt("zFirtsPerson", "FPCullHeadSubtree", 1) != 0;
    const int threshPct = options->ReadInt("zFirtsPerson", "FPHeadWeightPct", 50);
    const int clampedPct = threshPct < 10 ? 10 : (threshPct > 100 ? 100 : threshPct);
    g_fpHeadWeightThreshold = float(clampedPct) * 0.01f;

    g_pluginEnabled = options->ReadInt("zFirtsPerson", "Enabled", 1) != 0;
    g_cameraHeightOffset = LoadSlider("kCameraHeightOffset", kHeightSpec);
    g_neckForwardMaximum = LoadSlider("kNeckForwardMaximum", kNeckSpec);
    g_cameraForwardOffset = LoadSlider("kCameraForwardOffset", kForwardSpec);
    g_horizontalFovDegrees = LoadSlider("kHorizontalFovDegrees", kFovSpec);

    g_yawInfluenceMovement =
        (float)LoadChoice("XBipRotation", kYawInfluenceMovementSteps, 1) * 0.1f;
    g_mobsiParent = LoadChoice("XRotationMobParent", kMobsiParentCount, 0);

    g_nearClipEnabled = options->EntryExists("zFirtsPerson", "kNearClipZ") != 0;
    if (g_nearClipEnabled)
        g_nearClipZ = LoadSlider("kNearClipZ", kNearSpec);
}
void Game_Exit() {
    if (g_nativeFirstPersonActive)
        SetNativeFirstPerson(false);
    ResetHeadState();
    CloseMonitorLog();
}
void Game_PreLoop() {}
void Game_Loop() {
    // Hooks are registered through Union::CreateHook at module initialization.

    g_monitorElapsedSeconds += FrameDeltaTime();
    UpdateMonitorToggle();
    FpReport();
    if (ogame && ogame->GetGameWorld())
        MonitorLogFrame(player);

    if (g_pluginEnabled != g_nativeFirstPersonActive)
        SetNativeFirstPerson(g_pluginEnabled);
}
void Game_PostLoop() {}

void Game_MenuLoop() {}

TSaveLoadGameInfo& SaveLoadGameInfo = UnionCore::SaveLoadGameInfo;

void Game_SaveBegin() {}
void Game_SaveEnd() {}
void Game_LoadBegin_NewGame() { ResetLoadState(); }
void Game_LoadEnd_NewGame() {}
void Game_LoadBegin_SaveGame() { ResetLoadState(); }
void Game_LoadEnd_SaveGame() {}
void Game_LoadBegin_ChangeLevel() { ResetLoadState(); }
void Game_LoadEnd_ChangeLevel() {}
void Game_LoadBegin_Trigger() {}
void Game_LoadEnd_Trigger() {}
void Game_Pause() {}
void Game_Unpause() {}
void Game_DefineExternals() {}
void Game_ApplyOptions() {}

#define AppDefault True
CApplication* lpApplication = !CHECK_THIS_ENGINE ? Null :
    CApplication::CreateRefApplication(
        Enabled(AppDefault) Game_Entry,
        Enabled(AppDefault) Game_Init,
        Enabled(AppDefault) Game_Exit,
        Enabled(AppDefault) Game_PreLoop,
        Enabled(AppDefault) Game_Loop,
        Enabled(AppDefault) Game_PostLoop,
        Enabled(AppDefault) Game_MenuLoop,
        Enabled(AppDefault) Game_SaveBegin,
        Enabled(AppDefault) Game_SaveEnd,
        Enabled(AppDefault) Game_LoadBegin_NewGame,
        Enabled(AppDefault) Game_LoadEnd_NewGame,
        Enabled(AppDefault) Game_LoadBegin_SaveGame,
        Enabled(AppDefault) Game_LoadEnd_SaveGame,
        Enabled(AppDefault) Game_LoadBegin_ChangeLevel,
        Enabled(AppDefault) Game_LoadEnd_ChangeLevel,
        Enabled(AppDefault) Game_LoadBegin_Trigger,
        Enabled(AppDefault) Game_LoadEnd_Trigger,
        Enabled(AppDefault) Game_Pause,
        Enabled(AppDefault) Game_Unpause,
        Enabled(AppDefault) Game_DefineExternals,
        Enabled(AppDefault) Game_ApplyOptions
    );
