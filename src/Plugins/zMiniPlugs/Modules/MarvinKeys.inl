// Marvin-mode helpers and optional hotkeys.

static void PressMarvinKey(int key) {
    if (!ogame)
        return;

    int oldMode = ogame->game_testmode;
    ogame->game_testmode = 1;
    ogame->HandleEvent(key);
    ogame->game_testmode = oldMode;
}

// J: show the routine of the focused NPC; hide it when there is no focus.
static void PressJ() {
    if (!ogame)
        return;

    oCNpc* focus = player ? player->GetFocusNpc() : nullptr;
    if (!focus) {
        ogame->showRoutineNpc = nullptr;
        return;
    }

    PressMarvinKey(KEY_J);
}

static void ProcessPendingControl() {
    if (!g_controlPending)
        return;

    if (zcon && zcon->IsVisible()) {
        zcon->Hide();
        g_controlWait = 0;
        return;
    }

    if (++g_controlWait < 3)
        return;

    g_controlPending = false;
    PressMarvinKey(KEY_O);
}

static void RunConsole(const char* commandText) {
    if (!zcon || !ogame)
        return;

    int oldMode = ogame->game_testmode;
    ogame->game_testmode = 1;

    bool wasVisible = zcon->IsVisible() != 0;
    if (!wasVisible)
        zcon->Show();

    zcon->Evaluate(zSTRING(commandText));

    if (!wasVisible &&
        (std::strcmp(commandText, "kill") == 0 || std::strcmp(commandText, "toggle desktop") == 0))
        zcon->Hide();

    ogame->game_testmode = oldMode;
}

static void EditFocus() {
    if (!player)
        return;

    if (!player->GetFocusVob()) {
        MiniPrint("edit focus: no focus");
        return;
    }

    RunConsole("edit focus");
}

static void PressRepeating(int key, unsigned long& lastTick) {
    if (KeyToggled(key)) {
        PressMarvinKey(key);
        lastTick = GetTickCount();
        return;
    }

    if (KeyPressed(key)) {
        unsigned long now = GetTickCount();
        if (now - lastTick >= MINI_REPEAT_MS) {
            PressMarvinKey(key);
            lastTick = now;
        }
    }
}

static void ProcessMarvinKeys() {
    if (!ogame || !zinput)
        return;

    // F is also checked through Win32 because another plugin may consume its
    // engine-side toggle before this module sees it.
    static bool prevF = false;
    bool nowF = KeyPressed(KEY_F) || (GetAsyncKeyState('F') & 0x8000) != 0;
    bool fEdge = nowF && !prevF;
    prevF = nowF;

    // While the console is open, letters are text input.
    if (zcon && zcon->IsVisible())
        return;

    bool engineHandles = ogame->game_testmode != 0;
    bool alt = KeyPressed(KEY_LMENU) || KeyPressed(KEY_RMENU);

    if (alt) {
        if (KeyToggled(KEY_B))             { RunConsole("edit abilities"); return; }
        if (KeyToggled(KEY_F) || fEdge)    { EditFocus();                 return; }
        if (KeyToggled(KEY_R))             { ResurrectFocus();            return; }
        if (KeyToggled(KEY_K))             { RunConsole("kill");          return; }
        if (KeyToggled(KEY_T))             { RunConsole("toggle desktop");return; }

        if (!engineHandles) {
            static const int altKeys[] = { KEY_E, KEY_O, KEY_P, KEY_U };
            for (int i = 0; i < 4; i++) {
                if (KeyToggled(altKeys[i]))
                    PressMarvinKey(altKeys[i]);
            }
        }
        return;
    }

    if (KeyToggled(KEY_J)) {
        PressJ();
        return;
    }

    if (engineHandles)
        return;

    static unsigned long lastK = 0;
    static unsigned long lastF8 = 0;
    PressRepeating(KEY_K, lastK);
    PressRepeating(KEY_F8, lastF8);

    static const int keys[] = { KEY_F4, KEY_F5, KEY_F6, KEY_F9, KEY_G, KEY_O, KEY_T };
    for (int i = 0; i < 7; i++) {
        if (KeyToggled(keys[i]))
            PressMarvinKey(keys[i]);
    }
}
