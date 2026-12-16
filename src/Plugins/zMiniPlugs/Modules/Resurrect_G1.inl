// Gothic I Classic resurrection path.
// G1 uses ZS_Unconscious for the NPC stand-up sequence and needs the
// AIV_WASDEFEATEDBYSC guard to prevent duplicate experience rewards.

static bool ResurrectFocus() {
    if (!player)
        return false;

    oCNpc* target = nullptr;
    if (player->attribute[0] <= 0) {
        target = player;
    } else {
        oCNpc* focus = player->GetFocusNpc();
        if (focus && focus->attribute[0] <= 0)
            target = focus;
    }

    if (!target)
        return false;

    oCAniCtrl_Human* ac = target->anictrl;
    zCModel* model = target->GetModel();

    bool deadB = false;
    if (ac)
        deadB = ac->IsStateAniActive(ac->s_dead2) != 0 ||
                ac->IsStateAniActive(ac->s_fallenb) != 0;

    if (ac)
        ac->zMV_DO_SURFACE_ALIGN = ac->defaultSurfaceAlign;
    target->ResetXZRotationsWorld();
    target->SetPhysicsEnabled(1);
    if (ac)
        ac->SetPhysicsEnabled(1);

    target->attribute[0] = 1;
    target->ClearEM();
    target->SetBodyState(MINI_BS_LIE);

    if (ac && model) {
        int fallenAni = deadB ? ac->s_fallenb : ac->s_fallen;
        if (fallenAni <= 0)
            fallenAni = ac->s_fallen;
        if (fallenAni > 0)
            model->StartAni(fallenAni, 0);
    }

    if (target == player) {
        target->state.ClearAIState();
        target->SetMovLock(0);
        oCNpcFocus::SetFocusMode(FOCUS_NORMAL);
    } else {
        QueueDelayedRtn(target);
        target->aiscriptvars[MINI_AIV_WASDEFEATEDBYSC] = 1;
        target->enemy = nullptr;

        int zsUnconscious = parser ? parser->GetIndex("ZS_UNCONSCIOUS") : 0;
        if (zsUnconscious > 0) {
            // ZS_Unconscious may award monster XP in G1 regardless of the guard.
            // Preserve the hero's progression values around StartAIState.
            unsigned long oldExp = player->experience_points;
            unsigned long oldExpNext = player->experience_points_next_level;
            unsigned long oldLp = player->learn_points;
            int oldLevel = player->level;
            int oldHp = player->attribute[NPC_ATR_HITPOINTS];
            int oldHpMax = player->attribute[NPC_ATR_HITPOINTSMAX];

            target->state.StartAIState(zsUnconscious, 0, 0, 1.0f, 0);

            player->experience_points = oldExp;
            player->experience_points_next_level = oldExpNext;
            player->learn_points = oldLp;
            player->level = oldLevel;
            player->attribute[NPC_ATR_HITPOINTS] = oldHp;
            player->attribute[NPC_ATR_HITPOINTSMAX] = oldHpMax;
        }
    }

    target->StartFaceAni("S_NEUTRAL", 1.0f, -1.0f);
    return true;
}
