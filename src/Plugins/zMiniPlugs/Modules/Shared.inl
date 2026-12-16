// Shared state and helpers for zMiniPlugs.
// Included once per engine-specific translation unit.

static bool g_immortalOff = true;
static zCArray<oCNpc*> g_strippedNpcs;

static const int MINI_NPC_FLAG_IMMORTAL = 1 << 1;

static void MiniLog(const char* message) {
    OutputDebugStringA("[zMiniPlugs] ");
    OutputDebugStringA(message);
    OutputDebugStringA("\n");
}
