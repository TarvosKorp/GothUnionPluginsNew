// ───────────────────────── События Union ─────────────────────────
void Game_Entry() {
}

// Включение зеркала через конфиг INI [zMirrorWorld] Mirror=0/1
// (метод аналогичен Ref/Plugin.cpp: InsertChangeHandler + ReadInt).
void ApplyMirrorByValue(int value) {
    if (value != 0) value = 1;
    int nm = value ? MODE_GPU : MODE_OFF;
    if (nm == g_mode) return;
    g_mode = nm;
    g_failStreak = 0;
    SyncMouseFlip();
}

int Change_Mirror(zCOptionEntry& entry) {
    ApplyMirrorByValue(entry.varValueTemp.ToInt32());
    return 0;
}

void Game_Init() {
    if (!zoptions) return;
    zoptions->InsertChangeHandler("zMirrorWorld", "Mirror", Change_Mirror);
    ApplyMirrorByValue(zoptions->ReadInt("zMirrorWorld", "Mirror", 0));
}

void Game_Exit() {
    GfRelease();
    ZmRelease(g_fs.srv); ZmRelease(g_fs.tex); ZmRelease(g_fs.sampler);
    ZmRelease(g_fs.vs); ZmRelease(g_fs.ps); ZmRelease(g_fs.rs);
}

void Game_PreLoop() { }

void Game_Loop() {
}

void Game_PostLoop() { }

void Game_MenuLoop() { }

TSaveLoadGameInfo& SaveLoadGameInfo = UnionCore::SaveLoadGameInfo;

void Game_SaveBegin() { }
void Game_SaveEnd() { }

void LoadBegin() { }
void LoadEnd() { }

void Game_LoadBegin_NewGame() { LoadBegin(); }
void Game_LoadEnd_NewGame() { LoadEnd(); }

void Game_LoadBegin_SaveGame() { LoadBegin(); }
void Game_LoadEnd_SaveGame() { LoadEnd(); }

void Game_LoadBegin_ChangeLevel() { LoadBegin(); }
void Game_LoadEnd_ChangeLevel() { LoadEnd(); }

void Game_LoadBegin_Trigger() { }
void Game_LoadEnd_Trigger() { }

void Game_Pause() { }
void Game_Unpause() { }

void Game_DefineExternals() { }

void Game_ApplyOptions() { }

#define AppDefault True
CApplication* lpApplication = !CHECK_THIS_ENGINE ? Null : CApplication::CreateRefApplication(
    Enabled( AppDefault ) Game_Entry,
    Enabled( AppDefault ) Game_Init,
    Enabled( AppDefault ) Game_Exit,
    Enabled( AppDefault ) Game_PreLoop,
    Enabled( AppDefault ) Game_Loop,
    Enabled( AppDefault ) Game_PostLoop,
    Enabled( AppDefault ) Game_MenuLoop,
    Enabled( AppDefault ) Game_SaveBegin,
    Enabled( AppDefault ) Game_SaveEnd,
    Enabled( AppDefault ) Game_LoadBegin_NewGame,
    Enabled( AppDefault ) Game_LoadEnd_NewGame,
    Enabled( AppDefault ) Game_LoadBegin_SaveGame,
    Enabled( AppDefault ) Game_LoadEnd_SaveGame,
    Enabled( AppDefault ) Game_LoadBegin_ChangeLevel,
    Enabled( AppDefault ) Game_LoadEnd_ChangeLevel,
    Enabled( AppDefault ) Game_LoadBegin_Trigger,
    Enabled( AppDefault ) Game_LoadEnd_Trigger,
    Enabled( AppDefault ) Game_Pause,
    Enabled( AppDefault ) Game_Unpause,
    Enabled( AppDefault ) Game_DefineExternals,
    Enabled( AppDefault ) Game_ApplyOptions
);

// Ранние хуки D3D11CreateDevice — ставим при загрузке DLL (до Game_Entry),
// чтобы поймать создание устройства, если GD3D11 создаёт его позже плагина.
struct ZmEarlyHooksInit {
    ZmEarlyHooksInit() { ZmInstallEarlyHooks(); }
};
static ZmEarlyHooksInit g_earlyHooks;