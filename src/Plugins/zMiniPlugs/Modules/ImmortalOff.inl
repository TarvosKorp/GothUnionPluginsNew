// ImmortalOff — remove NPC_FLAG_IMMORTAL while enabled and restore only
// the flags that this module itself removed.

static bool ReadOptionWithDefault(const char* name, int defaultValue) {
    if (!zoptions)
        return defaultValue != 0;

    if (!zoptions->EntryExists("zMiniPlugs", name))
        zoptions->WriteInt("zMiniPlugs", name, defaultValue, 0);

    return zoptions->ReadInt("zMiniPlugs", name, defaultValue) != 0;
}

static void StripImmortalFlag() {
    if (!ogame)
        return;

    oCWorld* world = ogame->GetGameWorld();
    if (!world)
        return;

    auto node = world->voblist_npcs;
    while (node) {
        oCNpc* npc = node->data;
        if (npc && (npc->variousFlags & MINI_NPC_FLAG_IMMORTAL)) {
            npc->variousFlags &= ~MINI_NPC_FLAG_IMMORTAL;

            if (!g_strippedNpcs.IsInList(npc))
                g_strippedNpcs.InsertEnd(npc);
        }
        node = node->next;
    }
}

static void RestoreImmortalFlag() {
    if (ogame && g_strippedNpcs.GetNum() > 0) {
        oCWorld* world = ogame->GetGameWorld();
        if (world) {
            auto node = world->voblist_npcs;
            while (node) {
                oCNpc* npc = node->data;
                if (npc && g_strippedNpcs.IsInList(npc))
                    npc->variousFlags |= MINI_NPC_FLAG_IMMORTAL;
                node = node->next;
            }
        }
    }

    g_strippedNpcs.DeleteList();
}

static void PollImmortalOffOption() {
    static int counter = 0;
    if (!zoptions || ++counter < 30)
        return;

    counter = 0;
    const bool enabled = zoptions->ReadInt("zMiniPlugs", "ImmortalOff", 1) != 0;

    if (enabled != g_immortalOff) {
        g_immortalOff = enabled;
        if (!g_immortalOff)
            RestoreImmortalFlag();
    }
}
