// Smooth player marker and its rendering hooks.

static void PrepareSmoothArrow() {
    if (!g_pluginEnabled || !g_docOpen || !g_mapView ||
        g_arrowPreparedMap == g_mapView)
        return;

    g_mapView->ViewArrow.SetTextureAlpha(0);
    g_arrowPreparedMap = g_mapView;

    zSTRING northName("U.TGA");
    g_smoothArrowTexture = zCTexture::Load(northName, 0);
    g_smoothArrowTextureReady = (g_smoothArrowTexture != nullptr);

    if (g_smoothArrowTextureReady) {
        g_smoothArrowTexture->GetPixelSize(g_smoothArrowWidth, g_smoothArrowHeight);
    } else {
        g_smoothArrowWidth = 0;
        g_smoothArrowHeight = 0;
    }
}

static void DrawSmoothArrow() {
    if (!g_pluginEnabled || !g_docOpen || !g_mapView)
        return;

    oCNpc* hero = player;
    zCRenderer* renderer = zrenderer;
    if (!hero || !renderer)
        return;

    oCViewDocument& arrow = g_mapView->ViewArrow;
    if (!arrow.Texture || arrow.PixelSize.X < 4 || arrow.PixelSize.Y < 4)
        return;

    const DWORD now = GetTickCount();
    if (g_lastSmoothArrowAngleUpdate == 0 ||
        now - g_lastSmoothArrowAngleUpdate >= MAP_MARKER_UPDATE_MS) {
        zVEC3 at = hero->GetAtVectorWorld();
        float dx = at.n[0];
        float dy = -at.n[2];
        const float len = sqrtf(dx * dx + dy * dy);

        if (len >= 0.001f) {
            dx /= len;
            dy /= len;
            g_smoothArrowAngle = atan2f(dy, dx);
            g_lastSmoothArrowAngleUpdate = now;
        }
    }

    if (!g_smoothArrowTextureReady || !g_smoothArrowTexture ||
        g_smoothArrowWidth < 4 || g_smoothArrowHeight < 4)
        return;

    const int screenWidth = renderer->vid_xdim;
    const int screenHeight = renderer->vid_ydim;
    if (screenWidth < 320 || screenWidth > 16384 ||
        screenHeight < 200 || screenHeight > 16384)
        return;

    const float rotation = g_smoothArrowAngle - 1.57079632679f;
    const float c = cosf(rotation);
    const float sn = sinf(rotation);

    const int x = arrow.PixelPosition.X;
    const int y = arrow.PixelPosition.Y;
    const int currentW = arrow.PixelSize.X;
    const int currentH = arrow.PixelSize.Y;

    const int anchorOffsetX = g_nativeAnchorCorrectionReady
        ? g_nativeAnchorCorrectionX : currentW / 2;
    const int anchorOffsetY = g_nativeAnchorCorrectionReady
        ? g_nativeAnchorCorrectionY : currentH / 2;

    const float halfW = static_cast<float>(currentW) * 0.5f;
    const float halfH = static_cast<float>(currentH) * 0.5f;
    const float cx = static_cast<float>(x + anchorOffsetX) + halfW;
    const float cy = static_cast<float>(y + anchorOffsetY) + halfH;
    const int markerAlpha = (255 + g_mapCurrentAlpha + 1) / 2;

    const float lx[4] = { -halfW, halfW, halfW, -halfW };
    const float ly[4] = { -halfH, -halfH, halfH, halfH };
    const float tu[4] = { 0.f, 1.f, 1.f, 0.f };
    const float tv[4] = { 0.f, 0.f, 1.f, 1.f };

    zTRndSimpleVertex vertices[4];
    for (int i = 0; i < 4; ++i) {
        vertices[i].pos.n[0] = cx + c * lx[i] - sn * ly[i];
        vertices[i].pos.n[1] = cy + sn * lx[i] + c * ly[i];
        vertices[i].z = 1.f;
        vertices[i].uv.n[0] = tu[i];
        vertices[i].uv.n[1] = tv[i];
        vertices[i].color = zCOLOR(255, 255, 255, markerAlpha);
    }

    const int oldZWrite = renderer->GetZBufferWriteEnabled();
    const zTRnd_ZBufferCmp oldZCmp = renderer->GetZBufferCompare();
    const zTRnd_AlphaBlendFunc oldAlpha = renderer->GetAlphaBlendFunc();
    const int oldBilerp = renderer->GetBilerpFilterEnabled();

    renderer->SetZBufferWriteEnabled(FALSE);
    renderer->SetZBufferCompare(zRND_ZBUFFER_CMP_ALWAYS);
    renderer->SetAlphaBlendFunc(zRND_ALPHA_FUNC_BLEND);
    renderer->SetBilerpFilterEnabled(TRUE);
    renderer->SetViewport(0, 0, screenWidth, screenHeight);
    renderer->DrawPolySimple(g_smoothArrowTexture, vertices, 4);
    renderer->SetBilerpFilterEnabled(oldBilerp);
    renderer->SetAlphaBlendFunc(oldAlpha);
    renderer->SetZBufferCompare(oldZCmp);
    renderer->SetZBufferWriteEnabled(oldZWrite);
}

using MapUpdatePositionFn = void(__fastcall*)(oCViewDocumentMap*, void*);
static void __fastcall Hook_MapView_UpdatePosition(oCViewDocumentMap* self, void* edx);

static auto s_hookMapUpdatePosition =
    Union::CreateHook(SIGNATURE_OF(&oCViewDocumentMap::UpdatePosition),
        &Hook_MapView_UpdatePosition, Union::HookType::Hook_Detours);

static void __fastcall Hook_MapView_UpdatePosition(oCViewDocumentMap* self, void* edx) {
    if (self && g_pluginEnabled)
        self->ViewArrow.SetTextureAlpha(0);

    ((MapUpdatePositionFn)s_hookMapUpdatePosition)(self, edx);

    if (!self || !g_pluginEnabled)
        return;

    if (g_nativeAnchorMap != self) {
        g_nativeAnchorMap = self;
        g_nativeAnchorCaptured = false;
        g_nativeAnchorCorrectionReady = false;
        g_nativeAnchorCorrectionX = 0;
        g_nativeAnchorCorrectionY = 0;
    }

    const int nativeX = self->ViewArrow.PixelPosition.X;
    const int nativeY = self->ViewArrow.PixelPosition.Y;
    const int nativeW = self->ViewArrow.PixelSize.X;
    const int nativeH = self->ViewArrow.PixelSize.Y;

    if (!g_nativeAnchorCaptured && nativeW > 0 && nativeH > 0) {
        g_nativeAnchorX = nativeX;
        g_nativeAnchorY = nativeY;
        g_nativeAnchorCaptured = true;
    } else if (g_nativeAnchorCaptured && !g_nativeAnchorCorrectionReady) {
        const int dx = g_nativeAnchorX - nativeX;
        const int dy = g_nativeAnchorY - nativeY;
        if ((dx != 0 || dy != 0) &&
            dx >= -128 && dx <= 128 && dy >= -128 && dy <= 128) {
            g_nativeAnchorCorrectionX = dx;
            g_nativeAnchorCorrectionY = dy;
            g_nativeAnchorCorrectionReady = true;
        }
    }
}

using ViewBlitFn = void(__fastcall*)(zCViewPrint*, void*);
static void __fastcall Hook_ViewArrow_Blit(zCViewPrint* self, void* edx);

static auto s_hookViewBlit =
    Union::CreateHook(SIGNATURE_OF(&zCViewPrint::Blit),
        &Hook_ViewArrow_Blit, Union::HookType::Hook_Detours);

static void __fastcall Hook_ViewArrow_Blit(zCViewPrint* self, void* edx) {
    if (g_pluginEnabled && g_docOpen && g_mapView &&
        self == static_cast<zCViewPrint*>(&g_mapView->ViewArrow)) {
        g_mapView->ViewArrow.SetTextureAlpha(0);
    }

    ((ViewBlitFn)s_hookViewBlit)(self, edx);
}

using CheckObjectRoutinesFn = void(__fastcall*)(oCGame*, void*);
static void __fastcall Hook_Game_CheckObjectRoutines(oCGame* self, void* edx);

static auto s_hookCheckObjectRoutines =
    Union::CreateHook(SIGNATURE_OF(&oCGame::CheckObjectRoutines),
        &Hook_Game_CheckObjectRoutines, Union::HookType::Hook_Detours);

static void __fastcall Hook_Game_CheckObjectRoutines(oCGame* self, void* edx) {
    if (self == ogame)
        DrawSmoothArrow();

    ((CheckObjectRoutinesFn)s_hookCheckObjectRoutines)(self, edx);
}
