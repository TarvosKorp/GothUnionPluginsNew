// Game lifecycle hooks.

static void Game_Init() {
    InitializeUnBonusTrainOptions();
    UnBonusTrainLog("initialized");
}

static void Game_Exit() {}

static void Game_Loop() {
    UpdateUnBonusTrainCharacterMenu();
}

using UnBonusTrainOGameVoidFn = void(__fastcall*)(oCGame*, void*);
using UnBonusTrainDefineExternalsFn = void(__fastcall*)(oCGame*, void*, zCParser*);

static void __fastcall Hook_oCGame_Init_UnBonusTrain(oCGame* self, void* edx);
static void __fastcall Hook_oCGame_Done_UnBonusTrain(oCGame* self, void* edx);
static void __fastcall Hook_oCGame_Render_UnBonusTrain(oCGame* self, void* edx);
static void __fastcall Hook_oCGame_DefineExternals_UnBonusTrain(oCGame* self, void* edx, zCParser* gameParser);

static auto s_hookUnBonusTrainOGameInit =
    Union::CreateHook(SIGNATURE_OF(&oCGame::Init),
        &Hook_oCGame_Init_UnBonusTrain, Union::HookType::Hook_Detours);

static auto s_hookUnBonusTrainOGameDone =
    Union::CreateHook(SIGNATURE_OF(&oCGame::Done),
        &Hook_oCGame_Done_UnBonusTrain, Union::HookType::Hook_Detours);

static auto s_hookUnBonusTrainOGameRender =
    Union::CreateHook(SIGNATURE_OF(&oCGame::Render),
        &Hook_oCGame_Render_UnBonusTrain, Union::HookType::Hook_Detours);

static auto s_hookUnBonusTrainDefineExternals =
    Union::CreateHook(SIGNATURE_OF(&oCGame::DefineExternals_Ulfi),
        &Hook_oCGame_DefineExternals_UnBonusTrain, Union::HookType::Hook_Detours);

static void __fastcall Hook_oCGame_Init_UnBonusTrain(oCGame* self, void* edx) {
    ((UnBonusTrainOGameVoidFn)s_hookUnBonusTrainOGameInit)(self, edx);
    Game_Init();
}

static void __fastcall Hook_oCGame_Done_UnBonusTrain(oCGame* self, void* edx) {
    Game_Exit();
    ((UnBonusTrainOGameVoidFn)s_hookUnBonusTrainOGameDone)(self, edx);
}

static void __fastcall Hook_oCGame_Render_UnBonusTrain(oCGame* self, void* edx) {
    Game_Loop();
    ((UnBonusTrainOGameVoidFn)s_hookUnBonusTrainOGameRender)(self, edx);
}

static void __fastcall Hook_oCGame_DefineExternals_UnBonusTrain(
    oCGame* self, void* edx, zCParser* gameParser) {
    ((UnBonusTrainDefineExternalsFn)s_hookUnBonusTrainDefineExternals)(self, edx, gameParser);
    DefineUnBonusTrainExternals(gameParser);
}
