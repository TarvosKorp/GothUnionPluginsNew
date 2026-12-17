// ───────────────────────── Инверсия мыши по X вместе с зеркалом ─────────────────────────
bool g_mouseFlipApplied = false;
int g_baseFlipX = 0;

void SyncMouseFlip() {
    if (!zinput) return;
    int fx = 0, fy = 0;
    zinput->GetMouseFlipXY(fx, fy);
    if (MirrorOn() && !g_mouseFlipApplied) {
        g_baseFlipX = fx;
        zinput->SetMouseFlipXY(fx ? 0 : 1, fy);
        g_mouseFlipApplied = true;
    }
    else if (!MirrorOn() && g_mouseFlipApplied) {
        zinput->SetMouseFlipXY(g_baseFlipX, fy);
        g_mouseFlipApplied = false;
    }
}

// ───────────────────────── Класс объекта фокуса (для антисвопа/надписей) ─────────────────────────
bool ClassChainHas(zCVob* v, const char* wanted) {
    if (!v) return false;
    zCClassDef* d = v->_GetClassDef();
    while (d) {
        const char* cn = d->className.ToChar();
        if (cn && strcmp(cn, wanted) == 0) return true;
        d = d->baseClassDef;
    }
    return false;
}

bool IsFocusLockableNow() {
    zCVob* fv = (player && ogame) ? player->GetFocusVob() : NULL;
    if (!fv) return false;
    return ClassChainHas(fv, "oCMobContainer") || ClassChainHas(fv, "oCMobDoor") || ClassChainHas(fv, "oCMobLockable");
}

const std::vector<std::string>& FocusNamesCached() {
    static std::vector<std::string> cached;
    static int cachedFrame = -1;
    if (cachedFrame != g_frame) {
        cachedFrame = g_frame;
        cached.clear();
        zCVob* fv = (player && ogame) ? player->GetFocusVob() : NULL;
        if (fv) {
            if (ClassChainHas(fv, "oCNpc")) {
                const char* c = ((oCNpc*)fv)->name[0].ToChar();
                if (c && c[0]) cached.push_back(c);
            }
            else if (ClassChainHas(fv, "oCItem")) {
                const char* c = ((oCItem*)fv)->name.ToChar();
                if (c && c[0]) cached.push_back(c);
            }
            else if (ClassChainHas(fv, "oCMOB")) {
                const char* c = ((oCMOB*)fv)->GetName().ToChar();
                if (c && c[0]) cached.push_back(c);
                const char* c2 = ((oCMOB*)fv)->name.ToChar();
                if (c2 && c2[0] && strcmp(c2, c) != 0) cached.push_back(c2);
            }
        }
        if (ogame) {
            zSTRING n = oCNpcFocus::GetFocusName();
            const char* ch = n.ToChar();
            if (ch && ch[0] && strncmp(ch, "FOCUS_", 6) != 0) {
                bool exists = false;
                for (size_t i = 0; i < cached.size(); i++) if (cached[i] == ch) { exists = true; break; }
                if (!exists) cached.push_back(ch);
            }
        }
    }
    return cached;
}

std::string TrimStr(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    size_t b = s.find_last_not_of(" \t\r\n");
    if (a == std::string::npos) return std::string();
    return s.substr(a, b - a + 1);
}

int GoMirrorXVirtual(zCView* v, int x, int w) {
    if (!v) return x;
    int vsiz = v->vsizex;
    if (vsiz <= 0) vsiz = 8192;
    int right = v->vposx * 2 + vsiz;
    if (w > 0 && w < vsiz / 2) return right - (x + w);
    return right - 1 - x;
}

inline bool ShouldMirrorLabel() {
    return MirrorOn() && g_uiPhase && g_worldDepth == 0;
}

bool IsNonCenteredScreenLabel(zCView* self, int x, const zSTRING& s) {
    if (!self || self != screen || zCView::modal) return false;
    int w = self->FontSize(const_cast<zSTRING&>(s));
    int centeredX = (8192 - w) / 2;
    int dx = x - centeredX;
    return dx < -2 || dx > 2; // preserve PrintTimedCXY and other centered notices
}

bool IsRoutineNpcScreenLabel(zCView* self, int x, int y, const zSTRING& s) {
    if (!ShouldMirrorLabel() || !IsNonCenteredScreenLabel(self, x, s) || !ogame || !ogame->showRoutineNpc) return false;
    if (y < 0 || y >= 4096) return false; // routine/debug overlay occupies the upper screen region
    return true;
}

void MaybeMirrorLabel(zCView* self, int& x, int y, const zSTRING& s) {
    if (!ShouldMirrorLabel() || !self || g_inDebugHudPass) return;
    if (IsRoutineNpcScreenLabel(self, x, y, s) || (g_mirrorScreenPrintX && IsNonCenteredScreenLabel(self, x, s))) {
        int w = self->FontSize(const_cast<zSTRING&>(s));
        x = GoMirrorXVirtual(self, x, w);
        return;
    }
    const std::vector<std::string>& names = FocusNamesCached();
    if (names.empty()) return;
    const char* t = s.ToChar();
    if (!t) return;
    std::string ts = TrimStr(t);
    if (ts.empty()) return;
    bool match = false;
    for (size_t i = 0; i < names.size(); i++) {
        std::string fs = TrimStr(names[i]);
        if (fs.empty()) continue;
        if (_stricmp(ts.c_str(), fs.c_str()) == 0 ||
            (ts.size() > fs.size() && _strnicmp(ts.c_str(), fs.c_str(), fs.size()) == 0) ||
            (fs.size() > ts.size() && _strnicmp(fs.c_str(), ts.c_str(), ts.size()) == 0)) {
            match = true;
            break;
        }
    }
    if (!match) return;
    int w = self->FontSize(const_cast<zSTRING&>(s));
    x = GoMirrorXVirtual(self, x, w);
}

void __fastcall Hook_View_Print(zCView* self, void* edx, int x, int y, zSTRING const& s);
using View_PrintFn = void(__fastcall*)(zCView*, void*, int, int, zSTRING const&);
static auto s_hookView_Print = Union::CreateHook(SIGNATURE_OF(&zCView::Print), &Hook_View_Print, Union::HookType::Hook_Detours);
void __fastcall Hook_View_Print(zCView* self, void* edx, int x, int y, zSTRING const& s) {
    // Текст, напечатанный непосредственно во время zCWorld::Render (fbbox,
    // мировые debug-подписи и т. п.), иначе переворачивается вместе с пикселями.
    // Сохраняем исходную координату и выводим его поверх уже отражённой сцены.
    if (MirrorOn() && g_mainWorldPass && g_worldDepth > 0 && self) {
        DeferredWorldPrint item;
        item.view = self;
        item.x = x;
        item.y = y;
        item.width = self->FontSize(const_cast<zSTRING&>(s));
        int projectedX = self->anx((int)(g_lastProjectX + 0.5f));
        int projectDelta = projectedX - x;
        item.mirrorX = !g_inDebugHudPass && g_lastProjectFrame == g_frame && projectDelta >= -2 && projectDelta <= 2;
        item.text = s;
        g_deferredWorldPrints.push_back(item);
        return;
    }
    MaybeMirrorLabel(self, x, y, s);
    ((View_PrintFn)s_hookView_Print)(self, edx, x, y, s);
}

void FlushDeferredWorldPrints() {
    for (size_t i = 0; i < g_deferredWorldPrints.size(); ++i) {
        const DeferredWorldPrint& item = g_deferredWorldPrints[i];
        int x = (MirrorOn() && item.mirrorX) ? GoMirrorXVirtual(item.view, item.x, item.width) : item.x;
        // Вызываем trampoline напрямую: повторная постановка в очередь не нужна.
        ((View_PrintFn)s_hookView_Print)(item.view, NULL, x, item.y, item.text);
    }
    g_deferredWorldPrints.clear();
}

zCViewText* __fastcall Hook_View_CreateText3(zCView* self, void* edx, int x, int y, zSTRING const& s);
using ViewCreateTextMethod = zCViewText* (__thiscall zCView::*)(int, int, zSTRING const&);
using ViewCreateTextFn = zCViewText* (__fastcall*)(zCView*, void*, int, int, zSTRING const&);
static auto s_hookViewCreateText3 = Union::CreateHook(
    Union::Signature(static_cast<ViewCreateTextMethod>(&zCView::CreateText), "&zCView::CreateText"),
    &Hook_View_CreateText3, Union::HookType::Hook_Detours
);
zCViewText* __fastcall Hook_View_CreateText3(zCView* self, void* edx, int x, int y, zSTRING const& s) {
    if (IsRoutineNpcScreenLabel(self, x, y, s)) {
        int w = self->FontSize(const_cast<zSTRING&>(s));
        x = GoMirrorXVirtual(self, x, w);
        return ((ViewCreateTextFn)s_hookViewCreateText3)(self, edx, x, y, s);
    }
    if (ShouldMirrorLabel() && !g_inDebugHudPass && g_mirrorScreenPrintX && IsNonCenteredScreenLabel(self, x, s)) {
        int w = self->FontSize(const_cast<zSTRING&>(s));
        x = GoMirrorXVirtual(self, x, w);
        return ((ViewCreateTextFn)s_hookViewCreateText3)(self, edx, x, y, s);
    }
    // CreateText3 создаёт объект экранного текста, который выводится позднее
    // вместе с view. Если он создан из 3D-рендера, переносим его в зеркальную
    // экранную позицию, не отражая сами символы.
    if (MirrorOn() && g_mainWorldPass && g_worldDepth > 0 && self) {
        int w = self->FontSize(const_cast<zSTRING&>(s));
        if (g_inDebugHudPass) return ((ViewCreateTextFn)s_hookViewCreateText3)(self, edx, x, y, s);
        x = GoMirrorXVirtual(self, x, w);
    }
    else {
        MaybeMirrorLabel(self, x, y, s);
    }
    return ((ViewCreateTextFn)s_hookViewCreateText3)(self, edx, x, y, s);
}

// zCCamera::Project(float&, float&) is the projection path used by the engine's
// 3D-label helper. Remember its last screen X so deferred fbbox prints can be
// distinguished from fixed-position HUD debug strings in the same frame.
void __fastcall Hook_Camera_Project(zCCamera* self, void* edx, zVEC3 const* const v, float& x, float& y);
using CameraProjectMethod = void (__thiscall zCCamera::*)(zVEC3 const* const, float&, float&) const;
using CameraProjectFn = void(__fastcall*)(zCCamera*, void*, zVEC3 const* const, float&, float&);
static auto s_hookCameraProject = Union::CreateHook(
    Union::Signature(static_cast<CameraProjectMethod>(&zCCamera::Project), "&zCCamera::Project"),
    &Hook_Camera_Project, Union::HookType::Hook_Detours
);
void __fastcall Hook_Camera_Project(zCCamera* self, void* edx, zVEC3 const* const v, float& x, float& y) {
    ((CameraProjectFn)s_hookCameraProject)(self, edx, v, x, y);
    if (g_mainWorldPass && g_worldDepth > 0) {
        g_lastProjectX = x;
        g_lastProjectFrame = g_frame;
    }
}

// ───────────────────────── Контекстные хуки debug / waypoint ─────────────────────────
void __fastcall Hook_Game_ShowDebugInfos(oCGame* self, void* edx);
using Game_ShowDebugInfosFn = void(__fastcall*)(oCGame*, void*);
static auto s_hookGame_ShowDebugInfos = Union::CreateHook(SIGNATURE_OF(&oCGame::ShowDebugInfos), &Hook_Game_ShowDebugInfos, Union::HookType::Hook_Detours);
void __fastcall Hook_Game_ShowDebugInfos(oCGame* self, void* edx) {
    bool prev = g_inDebugHudPass;
    g_inDebugHudPass = true;
    ((Game_ShowDebugInfosFn)s_hookGame_ShowDebugInfos)(self, edx);
    g_inDebugHudPass = prev;
}

void __fastcall Hook_Npc_ShowDebugInfo(oCNpc* self, void* edx, zCCamera* cam);
using Npc_ShowDebugInfoFn = void(__fastcall*)(oCNpc*, void*, zCCamera*);
static auto s_hookNpc_ShowDebugInfo = Union::CreateHook(SIGNATURE_OF(&oCNpc::ShowDebugInfo), &Hook_Npc_ShowDebugInfo, Union::HookType::Hook_Detours);
void __fastcall Hook_Npc_ShowDebugInfo(oCNpc* self, void* edx, zCCamera* cam) {
    bool prev = g_inDebugHudPass;
    g_inDebugHudPass = true;
    ((Npc_ShowDebugInfoFn)s_hookNpc_ShowDebugInfo)(self, edx, cam);
    g_inDebugHudPass = prev;
}

void __fastcall Hook_Npc_ShowState(oCNpc* self, void* edx, int a, int b);
using Npc_ShowStateFn = void(__fastcall*)(oCNpc*, void*, int, int);
static auto s_hookNpc_ShowState = Union::CreateHook(SIGNATURE_OF(&oCNpc::ShowState), &Hook_Npc_ShowState, Union::HookType::Hook_Detours);
void __fastcall Hook_Npc_ShowState(oCNpc* self, void* edx, int a, int b) {
    bool prev = g_mirrorScreenPrintX;
    g_mirrorScreenPrintX = MirrorOn();
    ((Npc_ShowStateFn)s_hookNpc_ShowState)(self, edx, a, b);
    g_mirrorScreenPrintX = prev;
}

// zCWayNet::Draw(zCCamera*) emits labels and submits waypoint edges to Line3D.
// Labels are handled in screen space; the vanilla grid is corrected at DrawLineZ.
void __fastcall Hook_WayNet_Draw(zCWayNet* self, void* edx, zCCamera* cam);
using WayNet_DrawFn = void(__fastcall*)(zCWayNet*, void*, zCCamera*);
static auto s_hookWayNet_Draw = Union::CreateHook(SIGNATURE_OF(&zCWayNet::Draw), &Hook_WayNet_Draw, Union::HookType::Hook_Detours);
void __fastcall Hook_WayNet_Draw(zCWayNet* self, void* edx, zCCamera* cam) {
    bool prev = g_inWayNetDraw;
    bool prevLabels = g_mirrorScreenPrintX;
    bool prevDrawSeen = g_wayNetRendererDrawSeen;
    g_wayNetRendererDrawSeen = false;
    g_inWayNetDraw = MirrorOn();
    g_mirrorScreenPrintX = MirrorOn();
    ((WayNet_DrawFn)s_hookWayNet_Draw)(self, edx, cam);
    // Immediate Line3D calls have already reached DrawLineZ; otherwise the
    // line cache will be mirrored when it is flushed later in the frame.
    if (g_wayNetRendererDrawSeen) g_wayNetLineFlushPending = false;
    g_wayNetRendererDrawSeen = prevDrawSeen;
    g_mirrorScreenPrintX = prevLabels;
    g_inWayNetDraw = prev;
}

// Vanilla D3D7 draws waypoint Line3D segments through DrawLineZ after the
// scene backbuffer has already been mirrored. Correct projected pixel X here;
// pending line-cache flushes are limited to the frame that submitted Line3D.
void __fastcall Hook_RndD3D_DrawLineZ(zCRnd_D3D* self, void* edx, float x1, float y1, float z1, float x2, float y2, float z2, zCOLOR color);
using RndD3D_DrawLineZFn = void(__fastcall*)(zCRnd_D3D*, void*, float, float, float, float, float, float, zCOLOR);
static auto s_hookRndD3D_DrawLineZ = Union::CreateHook(SIGNATURE_OF(&zCRnd_D3D::DrawLineZ), &Hook_RndD3D_DrawLineZ, Union::HookType::Hook_Detours);
void __fastcall Hook_RndD3D_DrawLineZ(zCRnd_D3D* self, void* edx, float x1, float y1, float z1, float x2, float y2, float z2, zCOLOR color) {
    bool waypointGrid = MirrorOn() && FlipModeActive() &&
        (g_inWayNetDraw || (g_wayNetLineFlushPending && g_wayNetLineFlushFrame == g_frame));

    if (waypointGrid) {
        if (g_inWayNetDraw) g_wayNetRendererDrawSeen = true;
        if (zrenderer && zrenderer->vid_xdim > 0) {
            float width = (float)zrenderer->vid_xdim;
            x1 = width - x1;
            x2 = width - x2;
        }
    }

    // Waypoint grid is an overlay: ignore scene depth so meshes cannot
    // produce partially occluded / incorrectly clipped grid segments.
    IDirect3DDevice7* dev = waypointGrid ? zCRnd_D3D::xd3d_pd3dDevice7 : NULL;
    DWORD oldZEnable = TRUE;
    bool restoreZEnable = false;
    if (dev && SUCCEEDED(dev->GetRenderState(D3DRENDERSTATE_ZENABLE, &oldZEnable)) &&
        SUCCEEDED(dev->SetRenderState(D3DRENDERSTATE_ZENABLE, FALSE))) {
        restoreZEnable = true;
    }

    ((RndD3D_DrawLineZFn)s_hookRndD3D_DrawLineZ)(self, edx, x1, y1, z1, x2, y2, z2, color);

    if (restoreZEnable)
        dev->SetRenderState(D3DRENDERSTATE_ZENABLE, oldZEnable);
}

// Line3D is the actual waypoint-grid path in vanilla D3D7. Mark the cache
// so a later Flush can keep the renderer-side X correction scoped correctly.
void __fastcall Hook_LineCache_Line3D(zCLineCache* self, void* edx, zVEC3 const& a, zVEC3 const& b, zCOLOR color, int flags);
using LineCache_Line3DFn = void(__fastcall*)(zCLineCache*, void*, zVEC3 const&, zVEC3 const&, zCOLOR, int);
static auto s_hookLineCache_Line3D = Union::CreateHook(SIGNATURE_OF(&zCLineCache::Line3D), &Hook_LineCache_Line3D, Union::HookType::Hook_Detours);
void __fastcall Hook_LineCache_Line3D(zCLineCache* self, void* edx, zVEC3 const& a, zVEC3 const& b, zCOLOR color, int flags) {
    if (MirrorOn() && FlipModeActive() && g_inWayNetDraw) {
        g_wayNetLineFlushPending = true;
        g_wayNetLineFlushFrame = g_frame;
    }
    ((LineCache_Line3DFn)s_hookLineCache_Line3D)(self, edx, a, b, color, flags);
}

void __fastcall Hook_LineCache_Flush(zCLineCache* self, void* edx, zCViewBase* view);
using LineCache_FlushFn = void(__fastcall*)(zCLineCache*, void*, zCViewBase*);
static auto s_hookLineCache_Flush = Union::CreateHook(SIGNATURE_OF(&zCLineCache::Flush), &Hook_LineCache_Flush, Union::HookType::Hook_Detours);
void __fastcall Hook_LineCache_Flush(zCLineCache* self, void* edx, zCViewBase* view) {
    bool pending = g_wayNetLineFlushPending && g_wayNetLineFlushFrame == g_frame;
    ((LineCache_FlushFn)s_hookLineCache_Flush)(self, edx, view);
    if (pending) g_wayNetLineFlushPending = false;
}

// ───────────────────────── Клавиши: влево <-> вправо ─────────────────────────
inline unsigned short SwapLR(unsigned short key) {
    if (!MirrorOn() || !ogame || ogame->IsOnPause()) return key;
    if (zCView::modal) return key;
    // Lockable mobs use directional input for lockpicking; keep that input native.
    if (IsFocusLockableNow()) return key;
    switch (key) {
    case GAME_LEFT:        return GAME_RIGHT;
    case GAME_RIGHT:       return GAME_LEFT;
    case GAME_STRAFELEFT:  return GAME_STRAFERIGHT;
    case GAME_STRAFERIGHT: return GAME_STRAFELEFT;
    case GAME_ACTIONLEFT:  return GAME_ACTIONRIGHT;
    case GAME_ACTIONRIGHT: return GAME_ACTIONLEFT;
    default: return key;
    }
}

float __fastcall Hook_Input_GetState(zCInput_Win32* self, void* edx, unsigned short key);
using Input_GetStateFn = float(__fastcall*)(zCInput_Win32*, void*, unsigned short);
static auto s_hookInput_GetState = Union::CreateHook(SIGNATURE_OF(&zCInput_Win32::GetState), &Hook_Input_GetState, Union::HookType::Hook_Detours);
float __fastcall Hook_Input_GetState(zCInput_Win32* self, void* edx, unsigned short key) {
    return ((Input_GetStateFn)s_hookInput_GetState)(self, edx, SwapLR(key));
}

int __fastcall Hook_Input_GetToggled(zCInput_Win32* self, void* edx, unsigned short key);
using Input_GetToggledFn = int(__fastcall*)(zCInput_Win32*, void*, unsigned short);
static auto s_hookInput_GetToggled = Union::CreateHook(SIGNATURE_OF(&zCInput_Win32::GetToggled), &Hook_Input_GetToggled, Union::HookType::Hook_Detours);
int __fastcall Hook_Input_GetToggled(zCInput_Win32* self, void* edx, unsigned short key) {
    return ((Input_GetToggledFn)s_hookInput_GetToggled)(self, edx, SwapLR(key));
}

// ───────────────────────── Хук zCWorld::Render ─────────────────────────
inline bool IsMainWorld(zCWorld* w) {
    return ogame && w == (zCWorld*)ogame->GetGameWorld();
}

void __fastcall Hook_World_Render(zCWorld* self, void* edx, zCCamera& cam);
using World_RenderFn = void(__fastcall*)(zCWorld*, void*, zCCamera&);
static auto s_hookWorld_Render = Union::CreateHook(SIGNATURE_OF(&zCWorld::Render), &Hook_World_Render, Union::HookType::Hook_Detours);
void __fastcall Hook_World_Render(zCWorld* self, void* edx, zCCamera& cam) {
    bool main = IsMainWorld(self);
    bool prevUi = g_uiPhase;
    bool prevMainWorldPass = g_mainWorldPass;
    bool useFlip = FlipModeActive();                        // GPU-FLIP (ванилла)
    bool useScFlip = IsScreenFlipActive();                  // FLIP11 (GD3D11)

    if (useScFlip) AcquireD3D11();

    g_uiPhase = false;
    g_worldDepth++;
    if (main) {
        g_mainWorldPass = true;
        g_deferredWorldPrints.clear();
        g_lastProjectFrame = -1;
        g_wayNetLineFlushPending = false;
        g_wayNetLineFlushFrame = -1;
        g_frame++;
        g_frameMapOpen = MirrorOn() && MapOnScreenNow();
    }

    ((World_RenderFn)s_hookWorld_Render)(self, edx, cam);

    // Как и ванильный GPU-FLIP, отражаем уже готовый мир до начала UI-фазы.
    // Не используем Present: там HUD/ImGui уже могут быть частью backbuffer.
    if (main && useScFlip) MirrorFrameFlip11Scene();

    g_worldDepth--;
    if (main) {
        if (useFlip) MirrorFrame(true);
        // Теперь сцена уже отражена. Рисуем отложенные подписи поверх неё,
        // зеркаля только X-координату, а не сами символы.
        FlushDeferredWorldPrints();
        g_mainWorldPass = prevMainWorldPass;
        g_uiPhase = true;
    }
    else {
        g_uiPhase = prevUi;
        g_mainWorldPass = prevMainWorldPass;
    }
}
