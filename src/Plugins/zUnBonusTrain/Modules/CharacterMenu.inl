// Display trained values alongside the effective values in MENU_STATUS.

static void SetUnBonusTrainStatusText(const char* itemName, const zSTRING& value) {
    zSTRING name(itemName);
    zCMenuItem* item = zCMenuItem::GetByName(name);
    if (item)
        item->SetText(value, 0, 1);
}

static void UpdateUnBonusTrainCharacterMenu() {
    if (!g_unBonusTrainEnabled || !g_showRealStatsInCharMenu)
        return;

    zCMenu* activeMenu = zCMenu::GetActive();
    if (!activeMenu || activeMenu->GetName() != "MENU_STATUS")
        return;

    oCNpc* hero = player;
    if (!hero)
        return;

    zSTRING text;

    // Сила и Ловкость: обученное/общее (со слэшем, как у навыков)
    text = zSTRING(hero->aiscriptvars[81]) + "/" + zSTRING(hero->attribute[NPC_ATR_STRENGTH]);
    SetUnBonusTrainStatusText("MENU_ITEM_ATTRIBUTE_1", text);

    text = zSTRING(hero->aiscriptvars[82]) + "/" + zSTRING(hero->attribute[NPC_ATR_DEXTERITY]);
    SetUnBonusTrainStatusText("MENU_ITEM_ATTRIBUTE_2", text);

    // Мана: текущая/обученная_макс/общая_макс (чтобы не терять текущую ману)
    text = zSTRING(hero->attribute[NPC_ATR_MANA]) + "/" +
           zSTRING(hero->aiscriptvars[83]) + "/" +
           zSTRING(hero->attribute[NPC_ATR_MANAMAX]);
    SetUnBonusTrainStatusText("MENU_ITEM_ATTRIBUTE_3", text);

    const int trained1H = hero->aiscriptvars[84] < 10 ? 10 : hero->aiscriptvars[84];
    const int trained2H = hero->aiscriptvars[85] < 10 ? 10 : hero->aiscriptvars[85];
    const int trainedBow = hero->aiscriptvars[86] < 10 ? 10 : hero->aiscriptvars[86];
    const int trainedCrossbow = hero->aiscriptvars[87] < 10 ? 10 : hero->aiscriptvars[87];

    text = zSTRING(trained1H) + "%/" + zSTRING(hero->hitChance[NPC_HITCHANCE_1H]) + "%";
    SetUnBonusTrainStatusText("MENU_ITEM_TALENT_1", text);
    text = zSTRING(trained2H) + "%/" + zSTRING(hero->hitChance[NPC_HITCHANCE_2H]) + "%";
    SetUnBonusTrainStatusText("MENU_ITEM_TALENT_2", text);
    text = zSTRING(trainedBow) + "%/" + zSTRING(hero->hitChance[NPC_HITCHANCE_BOW]) + "%";
    SetUnBonusTrainStatusText("MENU_ITEM_TALENT_3", text);
    text = zSTRING(trainedCrossbow) + "%/" + zSTRING(hero->hitChance[NPC_HITCHANCE_CROSSBOW]) + "%";
    SetUnBonusTrainStatusText("MENU_ITEM_TALENT_4", text);
}
