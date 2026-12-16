// Plugin lifecycle and Framework hooks.

static void PollOptions() {
    static int counter = 0;
    if (!zoptions || ++counter < 30)
        return;

    counter = 0;

    bool immortalOff = zoptions->ReadInt("zMiniPlugs", "ImmortalOff", 1) != 0;
    if (immortalOff != g_immortalOff) {
        g_immortalOff = immortalOff;
        if (!g_immortalOff)
            RestoreImmortalFlag();
    }

    bool consoleAdds = zoptions->ReadInt("zMiniPlugs", "ConsoleAdds", 1) != 0;
    if (consoleAdds != g_consoleAdds) {
        g_consoleAdds = consoleAdds;
        if (!g_consoleAdds) {
            g_marvinKeysOn = false;
            g_controlPending = false;
        }
    }
}

static void Game_Init() {
    if (!zoptions)
        return;

    g_immortalOff = ReadOptionWithDefault("ImmortalOff", 1);
    g_consoleAdds = ReadOptionWithDefault("ConsoleAdds", 1);

    MiniLog(g_immortalOff ? "ImmortalOff = on" : "ImmortalOff = off");
    MiniLog(g_consoleAdds ? "ConsoleAdds = on" : "ConsoleAdds = off");
}

static void Game_Exit() {
    if (g_immortalOff)
        RestoreImmortalFlag();
}

static void Game_Loop() {
    PollOptions();
    EnsureConsoleHints();
    ProcessDelayedRtns();

    if (g_immortalOff)
        StripImmortalFlag();

    if (g_consoleAdds) {
        ProcessPendingControl();
        if (g_marvinKeysOn)
            ProcessMarvinKeys();
    }
}

static void Game_SaveBegin() {
    if (g_immortalOff)
        RestoreImmortalFlag();
}

static void Game_SaveEnd() {
    if (g_immortalOff)
        StripImmortalFlag();
}

static void LoadBegin() {
    g_strippedNpcs.DeleteList();
    g_controlPending = false;
    g_delayedCount = 0;
}

static void LoadEnd() {
    EnsureConsoleHints();
    if (g_immortalOff)
        StripImmortalFlag();
}

static void Game_LoadBegin_ChangeLevel() {
    if (g_immortalOff)
        RestoreImmortalFlag();
    LoadBegin();
}

// Union Framework hooks. SIGNATURE_OF resolves the correct address from the
// active Gothic API namespace; engine addresses are not hardcoded here.

using OGameVoidFn = void(__fastcall*)(oCGame*, void*);
using OGameSaveFn = void(__fastcall*)(oCGame*, void*, int, int);
using OGameLoadFn = void(__fastcall*)(oCGame*, void*, int, const zSTRING&);
using OGameLevelFn = void(__fastcall*)(oCGame*, void*, const zSTRING&, const zSTRING&);

static void __fastcall Hook_oCGame_Init(oCGame* self, void* vtable);
static void __fastcall Hook_oCGame_Done(oCGame* self, void* vtable);
static void __fastcall Hook_oCGame_Render(oCGame* self, void* vtable);
static void __fastcall Hook_oCGame_WriteSavegame(oCGame* self, void* vtable, int slot, int saveGlobals);
static void __fastcall Hook_oCGame_LoadGame(oCGame* self, void* vtable, int mode, const zSTRING& worldName);
static void __fastcall Hook_oCGame_LoadSavegame(oCGame* self, void* vtable, int slot, int loadGlobals);
static void __fastcall Hook_oCGame_ChangeLevel(oCGame* self, void* vtable, const zSTRING& levelPath, const zSTRING& startPoint);

static auto s_hookOGameInit =
    Union::CreateHook(SIGNATURE_OF(&oCGame::Init), &Hook_oCGame_Init, Union::HookType::Hook_Detours);

static auto s_hookOGameDone =
    Union::CreateHook(SIGNATURE_OF(&oCGame::Done), &Hook_oCGame_Done, Union::HookType::Hook_Detours);

static auto s_hookOGameRender =
    Union::CreateHook(SIGNATURE_OF(&oCGame::Render), &Hook_oCGame_Render, Union::HookType::Hook_Detours);

static auto s_hookOGameWriteSavegame =
    Union::CreateHook(SIGNATURE_OF(&oCGame::WriteSavegame), &Hook_oCGame_WriteSavegame, Union::HookType::Hook_Detours);

static auto s_hookOGameLoadGame =
    Union::CreateHook(SIGNATURE_OF(&oCGame::LoadGame), &Hook_oCGame_LoadGame, Union::HookType::Hook_Detours);

static auto s_hookOGameLoadSavegame =
    Union::CreateHook(SIGNATURE_OF(&oCGame::LoadSavegame), &Hook_oCGame_LoadSavegame, Union::HookType::Hook_Detours);

static auto s_hookOGameChangeLevel =
    Union::CreateHook(SIGNATURE_OF(&oCGame::ChangeLevel), &Hook_oCGame_ChangeLevel, Union::HookType::Hook_Detours);

static void __fastcall Hook_oCGame_Init(oCGame* self, void* vtable) {
    ((OGameVoidFn)s_hookOGameInit)(self, vtable);
    Game_Init();
}

static void __fastcall Hook_oCGame_Done(oCGame* self, void* vtable) {
    Game_Exit();
    ((OGameVoidFn)s_hookOGameDone)(self, vtable);
}

static void __fastcall Hook_oCGame_Render(oCGame* self, void* vtable) {
    Game_Loop();
    ((OGameVoidFn)s_hookOGameRender)(self, vtable);
}

static void __fastcall Hook_oCGame_WriteSavegame(oCGame* self, void* vtable, int slot, int saveGlobals) {
    Game_SaveBegin();
    ((OGameSaveFn)s_hookOGameWriteSavegame)(self, vtable, slot, saveGlobals);
    Game_SaveEnd();
}

static void __fastcall Hook_oCGame_LoadGame(oCGame* self, void* vtable, int mode, const zSTRING& worldName) {
    LoadBegin();
    ((OGameLoadFn)s_hookOGameLoadGame)(self, vtable, mode, worldName);
    LoadEnd();
}

static void __fastcall Hook_oCGame_LoadSavegame(oCGame* self, void* vtable, int slot, int loadGlobals) {
    LoadBegin();
    ((OGameSaveFn)s_hookOGameLoadSavegame)(self, vtable, slot, loadGlobals);
    LoadEnd();
}

static void __fastcall Hook_oCGame_ChangeLevel(oCGame* self, void* vtable, const zSTRING& levelPath, const zSTRING& startPoint) {
    Game_LoadBegin_ChangeLevel();
    ((OGameLevelFn)s_hookOGameChangeLevel)(self, vtable, levelPath, startPoint);
    LoadEnd();
}
