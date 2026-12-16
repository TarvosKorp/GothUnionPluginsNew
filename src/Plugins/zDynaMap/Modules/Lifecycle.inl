// Game lifecycle hooks.

static void Game_Init() {
    InitializeMapOptions();
}

static void Game_Exit() {
    ResetSmoothArrow();
    g_mapView = nullptr;
    g_docOpen = false;
}

static void Game_Loop() {
    UpdateMapFeatures();
}

using OGameVoidFn = void(__fastcall*)(oCGame*, void*);

static void __fastcall Hook_oCGame_Init(oCGame* self, void* edx);
static void __fastcall Hook_oCGame_Done(oCGame* self, void* edx);
static void __fastcall Hook_oCGame_Render(oCGame* self, void* edx);

static auto s_hookOGameInit =
    Union::CreateHook(SIGNATURE_OF(&oCGame::Init),
        &Hook_oCGame_Init, Union::HookType::Hook_Detours);

static auto s_hookOGameDone =
    Union::CreateHook(SIGNATURE_OF(&oCGame::Done),
        &Hook_oCGame_Done, Union::HookType::Hook_Detours);

static auto s_hookOGameRender =
    Union::CreateHook(SIGNATURE_OF(&oCGame::Render),
        &Hook_oCGame_Render, Union::HookType::Hook_Detours);

static void __fastcall Hook_oCGame_Init(oCGame* self, void* edx) {
    ((OGameVoidFn)s_hookOGameInit)(self, edx);
    Game_Init();
}

static void __fastcall Hook_oCGame_Done(oCGame* self, void* edx) {
    Game_Exit();
    ((OGameVoidFn)s_hookOGameDone)(self, edx);
}

static void __fastcall Hook_oCGame_Render(oCGame* self, void* edx) {
    Game_Loop();
    ((OGameVoidFn)s_hookOGameRender)(self, edx);
}
