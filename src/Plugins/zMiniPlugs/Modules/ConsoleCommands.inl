// ============================================================================
// BEGIN LOCAL MODULE: Modules/ConsoleCommands.inl
// ============================================================================
// Custom console commands and autocomplete.

static void CleanupNpcVisualsAndEquipment(oCNpc* npc) {
    if (!npc)
        return;

    // 1. В Gothic II (и G2A) у oCItem есть собственный PFX-эффект (например, свечение магического арбалета).
    // В Gothic I этого поля и метода RemoveEffect() нет.
#ifndef ENGINE_G1_ACTIVE
    auto clearItemEffect = [](oCItem* it) {
        if (it)
            it->RemoveEffect();
    };
#else
    auto clearItemEffect = [](oCItem*) {};
#endif

    // 2. Снимаем активное оружие и броню через штатные методы oCNpc
    oCItem* weapon = npc->GetWeapon();
    if (weapon) {
        clearItemEffect(weapon);
        npc->UnequipItem(weapon);
    }

    oCItem* ranged = npc->GetEquippedRangedWeapon();
    if (ranged) {
        clearItemEffect(ranged);
        npc->UnequipItem(ranged);
    }

    oCItem* melee = npc->GetEquippedMeleeWeapon();
    if (melee) {
        clearItemEffect(melee);
        npc->UnequipItem(melee);
    }

    oCItem* armor = npc->GetEquippedArmor();
    if (armor) {
        clearItemEffect(armor);
        npc->UnequipItem(armor);
    }

    // 3. Проходим по общему списку инвентаря (в G2A категории упразднены, поэтому GetNumItemsInCategory()
    // и GetItem(index) вызываются без аргумента категории).
#ifdef ENGINE_G1_ACTIVE
    for (int cat = 0; cat < INV_MAX; cat++) {
        int count = npc->inventory2.GetNumItemsInCategory(cat);
        for (int i = count - 1; i >= 0; i--) {
            oCItem* invItem = npc->inventory2.GetItem(cat, i);
            if (!invItem)
                continue;

            if (invItem->HasFlag(ITM_FLAG_ACTIVE))
                npc->UnequipItem(invItem);
        }
    }
#else
    int count = npc->inventory2.GetNumItemsInCategory();
    for (int i = count - 1; i >= 0; i--) {
        oCItem* invItem = npc->inventory2.GetItem(i);
        if (!invItem)
            continue;

        clearItemEffect(invItem);
        if (invItem->HasFlag(ITM_FLAG_ACTIVE))
            npc->UnequipItem(invItem);
    }
#endif

    // 4. Очищаем очередь сообщений (UnequipItem мог поставить анимацию убирания оружия).
    npc->ClearEM();
}

static bool DeleteFocus() {
    if (!player || !ogame)
        return false;

    oCWorld* world = ogame->GetGameWorld();
    if (!world)
        return false;

    zCVob* focus = player->GetFocusVob();
    if (!focus || focus == player)
        return false;

    oCNpc* npc = zDYNAMIC_CAST<oCNpc>(focus);
    oCItem* item = zDYNAMIC_CAST<oCItem>(focus);

    // Разрешаем безопасное удаление только предметов и NPC (живых и мёртвых)
    if (!npc && !item)
        return false;

    if (npc) {
        // Убираем NPC из списка снятого бессмертия, чтобы не хранить висячий указатель
        g_strippedNpcs.Remove(npc);

        // Убираем из очереди отложенного возврата к распорядку дня, если он там был
        for (int i = 0; i < g_delayedCount; ) {
            if (g_delayedRtns[i].npc == npc)
                RemoveDelayed(i);
            else
                i++;
        }

        // Сбрасываем отображение распорядка (клавиша J), если оно привязано к этому NPC
        if (ogame->showRoutineNpc == npc)
            ogame->showRoutineNpc = nullptr;

        // Прерываем текущие AI-действия и очищаем очередь сообщений перед удалением
        npc->ClearEM();
        npc->state.ClearAIState();

        // Снимаем экипировку и убираем эффекты с предметов до очистки инвентаря
        CleanupNpcVisualsAndEquipment(npc);

        // Полностью очищаем инвентарь NPC (критично для Rockfeller, Itemfeller, itemhoshi и др.),
        // чтобы сотни предметов не оставались висеть в глобальных списках мира (voblist_items)
        npc->inventory2.ClearInventory();
    } else if (item) {
#ifndef ENGINE_G1_ACTIVE
        item->RemoveEffect();
#endif
    }

    // Снимаем фокус с объекта до его удаления из мира
    if (player->GetFocusVob() == focus)
        player->SetFocusVob(nullptr);

    // Штатное удаление воба из мира (аналогично исчезновению трупов, стрел и подобранных предметов):
    // отвязывает от BSP-дерева, списков мира (voblist_npcs / voblist_items) и корректно освобождает память.
    world->RemoveVob(focus);
    return true;
}

static bool ApplyOverlayToFocus(const char* rawArgs, zSTRING& outMessage) {
    if (!player) {
        outMessage = "cheat overlaymds: no player";
        return false;
    }

    oCNpc* target = player->GetFocusNpc();
    if (!target) {
        outMessage = "cheat overlaymds: no target";
        return false;
    }

    zCModel* model = target->GetModel();
    if (!model) {
        outMessage = "cheat overlaymds: target has no model";
        return false;
    }

    // Извлекаем имя оверлея (поддерживаются варианты в кавычках и без них)
    char mdsBuffer[128];
    int outLen = 0;
    const char* p = rawArgs;

    while (*p == ' ' || *p == '\t')
        ++p;

    bool quoted = (*p == '"');
    if (quoted)
        ++p;

    while (*p && outLen < (int)sizeof(mdsBuffer) - 5) {
        if (quoted) {
            if (*p == '"')
                break;
        } else {
            if (*p == ' ' || *p == '\t')
                break;
        }
        mdsBuffer[outLen++] = (char)std::toupper((unsigned char)*p++);
    }
    mdsBuffer[outLen] = 0;

    if (outLen == 0) {
        outMessage = "cheat overlaymds: specify .mds name";
        return false;
    }

    if (outLen < 4 || std::strcmp(mdsBuffer + outLen - 4, ".MDS") != 0)
        std::strcpy(mdsBuffer + outLen, ".MDS");

    zSTRING mdsName(mdsBuffer);

    // 1. Сначала пробуем штатное наложение по имени
    int applied = model->ApplyModelProtoOverlay(mdsName);

    // 2. Если движок или zModelProtoExtender отклонил оверлей из-за несовпадения скелета (например, Humans на орке),
    // загружаем прототип принудительно без привязки к базовому скелету и вшиваем через указатель zCModelPrototype*.
    if (!applied) {
        zCModelPrototype* forcedProto = zCModelPrototype::Load(mdsName, nullptr);
        if (forcedProto) {
            applied = model->ApplyModelProtoOverlay(forcedProto);
            if (!applied && model->modelProtoList.GetNum() > 0) {
                model->modelProtoList.InsertEnd(forcedProto);
                applied = 1;
            }
        }
    }

    outMessage = zSTRING("cheat overlaymds: ") + mdsName + (applied ? " -> OK" : " -> FAILED");
    return applied != 0;
}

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

    if (std::strcmp(commandBuffer, "cheat delete") == 0) {
        MiniPrint(DeleteFocus() ? "cheat delete: done" : "cheat delete: no target");
        MiniLog("cheat delete");
        return true;
    }

    if (std::strcmp(commandBuffer, "cheat marvin") == 0) {
        g_marvinKeysOn = !g_marvinKeysOn;
        MiniPrint(g_marvinKeysOn ? "cheat marvin: ON" : "cheat marvin: OFF");
        MiniLog("cheat marvin");
        return true;
    }

    if (std::strcmp(commandBuffer, "cheat overlaymds") == 0 ||
        std::strncmp(commandBuffer, "cheat overlaymds ", 17) == 0) {
        const char* args = (std::strlen(commandBuffer) > 16) ? (commandBuffer + 17) : "";
        zSTRING msg;
        ApplyOverlayToFocus(args, msg);
        MiniPrint(msg.ToChar());
        MiniLog(msg.ToChar());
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
    zcon->Register("cheat delete", "safely remove the focused item or NPC from the world");
    zcon->Register("cheat marvin", "toggle marvin hotkeys without marvin mode");
    zcon->Register("cheat overlaymds", "apply an overlay .mds directly to the focused NPC model");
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
// ============================================================================
// END LOCAL MODULE: Modules/ConsoleCommands.inl
// ============================================================================
