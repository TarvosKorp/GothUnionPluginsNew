// Daedalus externals used by scripts to query plugin settings.

static int __cdecl External_UnBonusTrain_IsEnabled() {
    if (parser)
        parser->SetReturn(g_unBonusTrainEnabled ? 1 : 0);
    return 0;
}

static void DefineUnBonusTrainExternals(zCParser* gameParser) {
    if (!gameParser)
        return;

    gameParser->DefineExternal("zUnBonusTrain_IsEnabled",
        External_UnBonusTrain_IsEnabled, zPAR_TYPE_INT, zPAR_TYPE_VOID);
}
