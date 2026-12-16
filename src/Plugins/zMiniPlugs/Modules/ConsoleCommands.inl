// Custom console commands and autocomplete.

static void NormalizeCommand(const char* source, char* destination, int destinationSize) {
    int n = 0;
    bool pendingSpace = false;

    for (const char* p = source; *p && n < destinationSize - 2; ++p) {
        char c = (char)std::tolower((unsigned char)*p);
        if (c == ' ' || c == '\t') {
            pendingSpace = (n > 0);
            continue;
        }

        if (pendingSpace) {
            destination[n++] = ' ';
            pendingSpace = false;
        }
        destination[n++] = c;
    }

    destination[n] = 0;
}

static bool RunMiniCommand(const char* commandBuffer) {
    if (!g_consoleAdds)
        return false;

    if (std::strcmp(commandBuffer, "cheat control") == 0) {
        g_controlPending = true;
        g_controlWait = 0;
        MiniPrint("cheat control");
        MiniLog("cheat control");
        return true;
    }

    if (std::strcmp(commandBuffer, "cheat window") == 0) {
        PressMarvinKey(KEY_F3);
        MiniPrint("cheat window");
        MiniLog("cheat window");
        return true;
    }

    if (std::strcmp(commandBuffer, "cheat resurrect") == 0) {
        MiniPrint(ResurrectFocus() ? "cheat resurrect: done" : "cheat resurrect: no target");
        MiniLog("cheat resurrect");
        return true;
    }

    if (std::strcmp(commandBuffer, "cheat marvin") == 0) {
        g_marvinKeysOn = !g_marvinKeysOn;
        MiniPrint(g_marvinKeysOn ? "cheat marvin: ON" : "cheat marvin: OFF");
        MiniLog("cheat marvin");
        return true;
    }

    return false;
}

using ConsoleEvaluateFn = int(__fastcall*)(zCConsole*, void*, const zSTRING&);

static int __fastcall Hook_zCConsole_Evaluate(zCConsole* self, void* edx, const zSTRING& input);

static auto s_hookConsoleEvaluate =
    Union::CreateHook(SIGNATURE_OF(&zCConsole::Evaluate), &Hook_zCConsole_Evaluate, Union::HookType::Hook_Detours);

static int __fastcall Hook_zCConsole_Evaluate(zCConsole* self, void* edx, const zSTRING& input) {
    if (g_consoleAdds) {
        char commandBuffer[128];
        NormalizeCommand(input.ToChar(), commandBuffer, sizeof(commandBuffer));

        if (RunMiniCommand(commandBuffer)) {
            if (self)
                self->instr.Clear();
            return 1;
        }
    }

    return ((ConsoleEvaluateFn)s_hookConsoleEvaluate)(self, edx, input);
}

// Register hints once per console object. The commands themselves are not added
// as executable console functions; Evaluate intercepts them.
static zCConsole* g_hintedConsole = nullptr;

static void EnsureConsoleHints() {
    if (!g_consoleAdds || !zcon || zcon == g_hintedConsole)
        return;

    g_hintedConsole = zcon;
    zcon->Register("cheat control", "possess the focused NPC (key O)");
    zcon->Register("cheat window", "toggle window mode (key F3)");
    zcon->Register("cheat resurrect", "raise the dead NPC in focus (or the dead hero)");
    zcon->Register("cheat marvin", "toggle marvin hotkeys without marvin mode");
}

#ifdef ENGINE_G1_ACTIVE
// In Gothic I, B opens the status screen even when Alt is held. Suppress that
// one action while our Alt+B edit-abilities shortcut is active.
using NpcStatusFn = void(__fastcall*)(oCNpc*, void*);

static void __fastcall Hook_oCNpc_OpenScreen_Status(oCNpc* self, void* edx);

static auto s_hookNpcOpenStatus =
    Union::CreateHook(SIGNATURE_OF(&oCNpc::OpenScreen_Status), &Hook_oCNpc_OpenScreen_Status, Union::HookType::Hook_Detours);

static void __fastcall Hook_oCNpc_OpenScreen_Status(oCNpc* self, void* edx) {
    if (g_consoleAdds && g_marvinKeysOn &&
        (KeyPressed(KEY_LMENU) || KeyPressed(KEY_RMENU)))
        return;

    ((NpcStatusFn)s_hookNpcOpenStatus)(self, edx);
}
#endif
