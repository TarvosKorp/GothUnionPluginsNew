// ───────────────────────── Хук отрисовки карты ─────────────────────────
void __fastcall Hook_Rnd_DrawPolySimple(zCRnd_D3D* self, void* edx, zCTexture* tex, zTRndSimpleVertex* verts, int count);
using RndDrawPolySimpleFn = void(__fastcall*)(zCRnd_D3D*, void*, zCTexture*, zTRndSimpleVertex*, int);
static auto s_hookRndDrawPolySimple = Union::CreateHook(SIGNATURE_OF(&zCRnd_D3D::DrawPolySimple), &Hook_Rnd_DrawPolySimple, Union::HookType::Hook_Detours);
void __fastcall Hook_Rnd_DrawPolySimple(zCRnd_D3D* self, void* edx, zCTexture* tex, zTRndSimpleVertex* verts, int count) {
    // Карта (SELECT): зеркалим ТОЛЬКО квады карты — картинку и всё, что нарисовано после неё в её рамке (маячок).
    if (g_frameMapOpen && verts && count > 0 && count <= 64) {
        float mn = 1e30f, mx = -1e30f, my0 = 1e30f, my1 = -1e30f;
        for (int i = 0; i < count; i++) {
            float x = verts[i].pos.n[0], y = verts[i].pos.n[1];
            if (x < mn) mn = x; if (x > mx) mx = x; if (y < my0) my0 = y; if (y > my1) my1 = y;
        }
        std::string nm = "<null>";
        bool isPage = false;
        if (tex) {
            zSTRING zn = tex->GetObjectName();
            const char* c = zn.ToChar();
            nm = c ? c : "";
            isPage = (c && _strnicmp(c, "MAP", 3) == 0);
            if (!isPage && !g_mapPageSeen) {   // запасной признак: крупный текстурный квад
                zCRnd_D3D* rnd = (zCRnd_D3D*)zrenderer;
                if (rnd && rnd->xd3d_scrWidth > 0 && rnd->xd3d_scrHeight > 0 &&
                    (mx - mn) >= 0.3f * (float)rnd->xd3d_scrWidth && (my1 - my0) >= 0.4f * (float)rnd->xd3d_scrHeight) isPage = true;
            }
        }
        bool hit = false;
        if (isPage) { g_mapL = mn; g_mapR = mx; g_mapPageSeen = true; hit = true; }
        else if (g_mapPageSeen && mn >= g_mapL - 1.0f && mx <= g_mapR + 1.0f) hit = true;
        if (hit) {
            static std::vector<zTRndSimpleVertex> mcopy;
            if (mcopy.size() < (size_t)count) mcopy.resize(count);
            memcpy(&mcopy[0], verts, sizeof(zTRndSimpleVertex) * (size_t)count);
            float cx = g_mapL + g_mapR;
            for (int i = 0; i < count; i++) mcopy[i].pos.n[0] = cx - mcopy[i].pos.n[0];
            ((RndDrawPolySimpleFn)s_hookRndDrawPolySimple)(self, edx, tex, &mcopy[0], count);
            return;
        }
    }
    ((RndDrawPolySimpleFn)s_hookRndDrawPolySimple)(self, edx, tex, verts, count);
}

// ───────────────────────── Карта: детект ─────────────────────────
#if ZM_HOOK_MAP
bool DocDlgOnScreen() {
    if (!screen) return false;
    oCDocumentManager& dm = oCDocumentManager::GetDocumentManager();
    zCViewDialog* dlg = dm.DlgDocumentMain;
    if (!dlg) return false;
    int guard = 0;
    for (zCView* v = screen->childs.root; v && guard < 512; v = v->next, guard++)
        if ((void*)v == (void*)dlg) return true;
    return false;
}

bool DocMgrEnabled() {
    oCDocumentManager& dm = oCDocumentManager::GetDocumentManager();
    return dm.GetEnableHandleEvent() != 0;
}

int MapSignals() {
    int s = 0;
    if (g_mapView) s |= 1;
    if (g_mapDocIsMap) s |= 2;
    if (ogame && screen) {
        if (DocDlgOnScreen()) s |= 4;
        if (DocMgrEnabled()) s |= 8;
    }
    return s;
}

bool MapOnScreenNow() {
    if (!ogame || !screen) return false;
    int s = MapSignals();
    if (!(s & 1) || !(s & 2)) return false;
    return (s & 8) != 0;
}

void __fastcall Hook_MapScreen_Show(oCMapScreen* self, void* edx, int a);
using MapScreenShowFn = void(__fastcall*)(oCMapScreen*, void*, int);
static auto s_hookMapScreenShow = Union::CreateHook(SIGNATURE_OF(&oCMapScreen::Show), &Hook_MapScreen_Show, Union::HookType::Hook_Detours);
void __fastcall Hook_MapScreen_Show(oCMapScreen* self, void* edx, int a) {
    bool outer = (g_docShowDepth == 0);
    if (outer) g_mapUpdInShow = false;
    g_docShowDepth++;
    ((MapScreenShowFn)s_hookMapScreenShow)(self, edx, a);
    g_docShowDepth--;
    if (outer && (g_mapUpdInShow || g_frame - g_mapUpdFrame <= 2)) g_mapDocIsMap = true;
}

void __fastcall Hook_DocMan_Show(oCDocumentManager* self, int id);
using DocManShowFn = void(__fastcall*)(oCDocumentManager*, int);
static auto s_hookDocManShow = Union::CreateHook(SIGNATURE_OF(&oCDocumentManager::Show), &Hook_DocMan_Show, Union::HookType::Hook_Detours);
void __fastcall Hook_DocMan_Show(oCDocumentManager* self, int id) {
    bool outer = (g_docShowDepth == 0);
    if (outer) g_mapUpdInShow = false;
    g_docShowDepth++;
    ((DocManShowFn)s_hookDocManShow)(self, id);
    g_docShowDepth--;
    if (!outer) return;
    bool isMap = g_mapUpdInShow || (g_frame - g_mapUpdFrame <= 2);
    oCViewDocument* d = self->GetDocumentView(id);
    if (!isMap && d && g_mapView && (void*)d == (void*)g_mapView) isMap = true;
    g_mapDocIsMap = isMap;
    if (!isMap && (!d || (void*)d != (void*)g_mapView))
        g_mapView = NULL;
}

void __fastcall Hook_MapView_UpdatePosition(oCViewDocumentMap* self);
using MapViewUpdatePositionFn = void(__fastcall*)(oCViewDocumentMap*);
static auto s_hookMapViewUpdatePosition = Union::CreateHook(SIGNATURE_OF(&oCViewDocumentMap::UpdatePosition), &Hook_MapView_UpdatePosition, Union::HookType::Hook_Detours);
void __fastcall Hook_MapView_UpdatePosition(oCViewDocumentMap* self) {
    ((MapViewUpdatePositionFn)s_hookMapViewUpdatePosition)(self);
    g_mapView = self;
    g_mapUpdFrame = g_frame;
    if (g_docShowDepth > 0) g_mapUpdInShow = true;
}

// zCRnd_D3D::Vid_Blit — конец кадра (сброс флагов карты)
void __fastcall Hook_Rnd_VidBlit(zCRnd_D3D* self, void* edx, int a, tagRECT* r1, tagRECT* r2);
using RndVidBlitFn = void(__fastcall*)(zCRnd_D3D*, void*, int, tagRECT*, tagRECT*);
static auto s_hookRndVidBlit = Union::CreateHook(SIGNATURE_OF(&zCRnd_D3D::Vid_Blit), &Hook_Rnd_VidBlit, Union::HookType::Hook_Detours);
void __fastcall Hook_Rnd_VidBlit(zCRnd_D3D* self, void* edx, int a, tagRECT* r1, tagRECT* r2) {
    g_frameMapOpen = false;
    g_mapPageSeen = false;
    ((RndVidBlitFn)s_hookRndVidBlit)(self, edx, a, r1, r2);
}
#else
int MapSignals() { return 0; }
bool MapOnScreenNow() { return false; }
#endif
