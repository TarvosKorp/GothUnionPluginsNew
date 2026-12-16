// Persistent settings and option-menu change handlers.

static int Change_UnBonusTrainEnabled(zCOptionEntry& entry) {
    g_unBonusTrainEnabled = entry.varValueTemp.ToInt() != 0;
    return 0;
}

static int Change_ShowRealStatsInCharMenu(zCOptionEntry& entry) {
    g_showRealStatsInCharMenu = entry.varValueTemp.ToInt() != 0;
    return 0;
}

static void InitializeUnBonusTrainOptions() {
    if (!zoptions)
        return;

    zoptions->InsertChangeHandler("zUnBonusTrain", "Enabled", Change_UnBonusTrainEnabled);
    zoptions->InsertChangeHandler("zUnBonusTrain", "ShowRealStatsInCharMenu", Change_ShowRealStatsInCharMenu);

    g_unBonusTrainEnabled = zoptions->ReadInt("zUnBonusTrain", "Enabled", 1) != 0;
    g_showRealStatsInCharMenu = zoptions->ReadInt("zUnBonusTrain", "ShowRealStatsInCharMenu", 1) != 0;
}
