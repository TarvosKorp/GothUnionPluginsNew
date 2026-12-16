// Persistent settings and option-menu change handlers.

static int Change_UnBonusTrainEnabled(zCOptionEntry& entry) {
    g_unBonusTrainEnabled = entry.varValueTemp.ToInt() != 0;
    return 0;
}

static int Change_ShowStatsWhenTraining(zCOptionEntry& entry) {
    g_showStatsWhenTraining = entry.varValueTemp.ToInt() != 0;
    return 0;
}

static int Change_TrainerMaxAgainstEffective(zCOptionEntry& entry) {
    g_trainerMaxAgainstEffective = entry.varValueTemp.ToInt() != 0;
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
    zoptions->InsertChangeHandler("zUnBonusTrain", "ShowStatsWhenTraining", Change_ShowStatsWhenTraining);
    zoptions->InsertChangeHandler("zUnBonusTrain", "TrainerMaxAgainstEffective", Change_TrainerMaxAgainstEffective);
    zoptions->InsertChangeHandler("zUnBonusTrain", "ShowRealStatsInCharMenu", Change_ShowRealStatsInCharMenu);

    g_unBonusTrainEnabled = zoptions->ReadInt("zUnBonusTrain", "Enabled", 1) != 0;
    g_showStatsWhenTraining = zoptions->ReadInt("zUnBonusTrain", "ShowStatsWhenTraining", 0) != 0;
    g_trainerMaxAgainstEffective = zoptions->ReadInt("zUnBonusTrain", "TrainerMaxAgainstEffective", 0) != 0;
    g_showRealStatsInCharMenu = zoptions->ReadInt("zUnBonusTrain", "ShowRealStatsInCharMenu", 1) != 0;
}
