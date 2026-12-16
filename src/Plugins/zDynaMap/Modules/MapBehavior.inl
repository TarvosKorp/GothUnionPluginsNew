// Map state, movement unlock, mouse turning and configurable map fade.

static void RefreshMapState() {
    static DWORD lastCheck = 0;
    const DWORD now = GetTickCount();
    if (now - lastCheck < 50)
        return;
    lastCheck = now;

    oCViewDocumentMap* current = FindMapView();
    if (current == g_mapView)
        return;

    g_mapView = current;
    g_docOpen = current != nullptr;
    g_mapOpenedAt = g_docOpen ? now : 0;
    g_frameDx = 0.0f;

    g_nativeAnchorMap = current;
    g_nativeAnchorCaptured = false;
    g_nativeAnchorCorrectionReady = false;
    g_nativeAnchorCorrectionX = 0;
    g_nativeAnchorCorrectionY = 0;

    ResetSmoothArrow();
}

static void UnlockMovement() {
    if (!g_pluginEnabled || !g_docOpen)
        return;

    oCNpc* hero = player;
    if (hero && hero->IsMovLock())
        hero->SetMovLock(0);
}

static void UpdateMapMarker() {
    if (!g_pluginEnabled || !g_docOpen || !g_mapView)
        return;

    static DWORD last = 0;
    const DWORD now = GetTickCount();
    if (g_mapOpenedAt != 0 && now - g_mapOpenedAt < 50)
        return;
    if (now - last < MAP_MARKER_UPDATE_MS)
        return;
    last = now;

    g_mapView->UpdatePosition();
    PrepareSmoothArrow();
}

static void ApplyMouseTurn() {
    if (!g_pluginEnabled || !g_docOpen) {
        g_frameDx = 0.0f;
        return;
    }

    const float dx = g_frameDx;
    g_frameDx = 0.0f;
    if (dx == 0.0f)
        return;

    if (oCNpc* hero = player)
        hero->RotateWorldY(dx * MAP_MOUSE_DEGREES_PER_UNIT);
}

static void FadeMap() {
    static oCViewDocumentMap* lastMap = nullptr;
    static oCViewDocument* lastPage = nullptr;
    static zTRnd_AlphaBlendFunc originalMapBlend = zRND_ALPHA_FUNC_MAT_DEFAULT;
    static zTRnd_AlphaBlendFunc originalPageBlend = zRND_ALPHA_FUNC_MAT_DEFAULT;
    static int alpha = 255;
    static DWORD lastTick = 0;

    const DWORD now = GetTickCount();
    if (g_mapView != lastMap) {
        lastMap = g_mapView;
        lastPage = nullptr;
        alpha = 255;
        g_mapCurrentAlpha = 255;
        lastTick = now;
        if (g_mapView)
            originalMapBlend = g_mapView->TextureFuncAlpha;
    }

    if (!g_mapView)
        return;

    oCViewDocument* page = g_mapView->ViewPageMap;
    if (page && page != lastPage) {
        lastPage = page;
        originalPageBlend = page->TextureFuncAlpha;
    }

    const bool moving =
        (GetAsyncKeyState('W') & 0x8000) != 0 ||
        (GetAsyncKeyState('S') & 0x8000) != 0 ||
        (GetAsyncKeyState('A') & 0x8000) != 0 ||
        (GetAsyncKeyState('D') & 0x8000) != 0 ||
        (GetAsyncKeyState('Q') & 0x8000) != 0 ||
        (GetAsyncKeyState('E') & 0x8000) != 0 ||
        (GetAsyncKeyState(VK_UP) & 0x8000) != 0 ||
        (GetAsyncKeyState(VK_DOWN) & 0x8000) != 0 ||
        (GetAsyncKeyState(VK_LEFT) & 0x8000) != 0 ||
        (GetAsyncKeyState(VK_RIGHT) & 0x8000) != 0;

    const int movingAlpha = (255 * (100 - g_mapTransparency) + 50) / 100;
    const bool graceFinished = g_mapOpenedAt != 0 &&
        static_cast<DWORD>(now - g_mapOpenedAt) >= MAP_OPEN_GRACE_MS;
    const int target = (g_pluginEnabled && g_mapAlphaEnabled &&
        moving && graceFinished) ? movingAlpha : 255;

    DWORD elapsed = now - lastTick;
    lastTick = now;
    if (elapsed > 50)
        elapsed = 50;

    if (alpha != target && elapsed != 0) {
        int range = 255 - movingAlpha;
        if (range < 1)
            range = 255;

        int step = (range * static_cast<int>(elapsed) +
            MAP_FADE_DURATION_MS - 1) / MAP_FADE_DURATION_MS;
        if (step < 1)
            step = 1;

        if (alpha < target) {
            alpha += step;
            if (alpha > target)
                alpha = target;
        } else {
            alpha -= step;
            if (alpha < target)
                alpha = target;
        }
    }

    g_mapCurrentAlpha = alpha;

    const zTRnd_AlphaBlendFunc mapBlend = (alpha < 255)
        ? zRND_ALPHA_FUNC_BLEND : originalMapBlend;
    g_mapView->SetTextureAlphaBlendFunc(mapBlend);
    g_mapView->SetTextureAlpha(alpha);

    if (page) {
        const zTRnd_AlphaBlendFunc pageBlend = (alpha < 255)
            ? zRND_ALPHA_FUNC_BLEND : originalPageBlend;
        page->SetTextureAlphaBlendFunc(pageBlend);
        page->SetTextureAlpha(alpha);
    }
}

using InputGetMousePosFn = void(__fastcall*)(zCInput_Win32*, void*, float&, float&, float&);
static void __fastcall Hook_Input_GetMousePos(
    zCInput_Win32* self, void* edx, float& x, float& y, float& z);

static auto s_hookInputGetMousePos =
    Union::CreateHook(SIGNATURE_OF(&zCInput_Win32::GetMousePos),
        &Hook_Input_GetMousePos, Union::HookType::Hook_Detours);

static void __fastcall Hook_Input_GetMousePos(
    zCInput_Win32* self, void* edx, float& x, float& y, float& z) {
    ((InputGetMousePosFn)s_hookInputGetMousePos)(self, edx, x, y, z);

    if (g_docOpen && fabsf(x) > fabsf(g_frameDx))
        g_frameDx = x;
}

static void UpdateMapFeatures() {
    RefreshMapState();
    UnlockMovement();
    ApplyMouseTurn();
    UpdateMapMarker();
    FadeMap();
}
