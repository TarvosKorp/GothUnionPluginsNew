// Shared state and helpers for zMiniPlugs.
// Included once per engine-specific translation unit.

static bool g_immortalOff = true;
static bool g_consoleAdds = true;

static bool g_marvinKeysOn = false;
static bool g_controlPending = false;
static int g_controlWait = 0;

static const int MINI_NPC_FLAG_IMMORTAL = 1 << 1;
static const int MINI_BS_LIE = 12;
static const unsigned long MINI_REPEAT_MS = 50;

#if ENGINE == Engine_G1
static const int MINI_AIV_WASDEFEATEDBYSC = 19;
#endif

static zCArray<oCNpc*> g_strippedNpcs;

static void MiniLog(const char* message) {
    OutputDebugStringA("[zMiniPlugs] ");
    OutputDebugStringA(message);
    OutputDebugStringA("\n");
}

static void MiniPrint(const char* message) {
    if (screen)
        screen->PrintTimedCXY(message, 2500.0f, nullptr);
}

static bool KeyPressed(int key) {
    return zinput && zinput->KeyPressed(key) != 0;
}

static bool KeyToggled(int key) {
    return zinput && zinput->KeyToggled(key) != 0;
}
