// Shared state and output helpers.

static bool g_unBonusTrainEnabled = true;
static bool g_showStatsWhenTraining = false;
static bool g_trainerMaxAgainstEffective = false;
static bool g_showRealStatsInCharMenu = true;

static void UnBonusTrainLog(const char* message) {
    Union::StringANSI::Format("[zUnBonusTrain] {0}", message).StdPrintLine();
}

static void UnBonusTrainPrint(const zSTRING& message) {
    if (screen)
        screen->PrintTimedCXY(message.ToChar(), 5000.0f, nullptr);
}
