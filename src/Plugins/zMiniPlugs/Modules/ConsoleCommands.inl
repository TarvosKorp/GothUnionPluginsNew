// ============================================================================
// BEGIN LOCAL MODULE: Modules/ConsoleCommands.inl
// ============================================================================
// Custom console commands and autocomplete.

static void CleanupNpcVisualsAndEquipment(oCNpc* npc) {
    if (!npc)
        return;

    // 1. Останавливаем активные визуальные эффекты (oCVisualFX / PFX), висящие на самом NPC
    // (например, горение, заморозка, ауры, магические щиты и эффекты заклинаний).
    for (int i = npc->activeVobFX.GetNumInList() - 1; i >= 0; i--) {
        oCVisualFX* vfx = npc->activeVobFX[i];
        if (vfx)
            vfx->Stop(1);
    }

    // 2. Снимаем всё экипированное снаряжение до очистки инвентаря, чтобы движок штатно
    // вызвал RemoveEffect() / UnEquipItem() и погасил PFX-эффекты на слотах модели
    // (например, свечение магического арбалета на спине у itemhoshi).
    oCItem* weapon = npc->GetWeapon();
    if (weapon)
        npc->UnequipItem(weapon);

    oCItem* ranged = npc->GetEquippedRangedWeapon();
    if (ranged)
        npc->UnequipItem(ranged);

    oCItem* melee = npc->GetEquippedMeleeWeapon();
    if (melee)
        npc->UnequipItem(melee);

    oCItem* armor = npc->GetEquippedArmor();
    if (armor)
        npc->UnequipItem(armor);

    // Дополнительно проходим по всем слотам инвентаря на случай других экипированных предметов
    // (щиты, шлемы, пояса, амулеты, кольца, руны и свитки) и гасим их возможные эффекты.
    for (int cat = 0; cat < INV_MAX; cat++) {
        int count = npc->inventory2.GetNumItemsInCategory(cat);
        for (int i = count - 1; i >= 0; i--) {
            oCItem* invItem = npc->inventory2.GetItem(cat, i);
            if (!invItem)
                continue;

            if (invItem->HasFlag(ITM_FLAG_ACTIVE))
                npc->UnequipItem(invItem);

            invItem->RemoveEffect();
        }
    }

    // 3. Очищаем очередь сообщений ещё раз, так как UnequipItem мог поставить анимацию убирания оружия.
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

        // Гасим активные VFX на NPC, снимаем экипировку и убираем эффекты с предметов
        CleanupNpcVisualsAndEquipment(npc);

        // Полностью очищаем инвентарь NPC (критично для Rockfeller, Itemfeller, itemhoshi и др.),
        // чтобы сотни предметов не оставались висеть в глобальных списках мира (voblist_items)
        npc->inventory2.ClearInventory();
    } else if (item) {
        // На случай, если у отдельно лежащего предмета запущен кастомный PFX-эффект
        item->RemoveEffect();
    }

    // Снимаем фокус с объекта до его удаления из мира
    if (player->GetFocusVob() == focus)
        player->SetFocusVob(nullptr);

    // Штатное удаление воба из мира (аналогично исчезновению трупов, стрел и подобранных предметов):
    // отвязывает от BSP-дерева, списков мира (voblist_npcs / voblist_items) и корректно освобождает память.
    world->RemoveVob(focus);
    return true;
}

static void NormalizeCommand(const char* source, char* destination, int destinationSize) {
    int n = 0;
    bool pendingSpace = false;

    for (const char* p = source; *p && n < destinationSize - 2; ++p) {
        char c = (char)std::tolower((unsigned char)*p);
        if (c == ' ' || c == '	') {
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
