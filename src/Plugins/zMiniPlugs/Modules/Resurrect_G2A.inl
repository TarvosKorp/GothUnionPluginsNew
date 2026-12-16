// Gothic II: Night of the Raven resurrection path.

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

    // Read the active death animation before changing the NPC state.
    bool deadB = false;
    if (ac)
        deadB = ac->IsStateAniActive(ac->s_dead2) != 0;

    // Restore surface alignment and physics.
    if (ac)
        ac->zMV_DO_SURFACE_ALIGN = ac->defaultSurfaceAlign;
    target->ResetXZRotationsWorld();
    target->SetPhysicsEnabled(1);
    if (ac)
        ac->SetPhysicsEnabled(1);

    // Restore minimal health and enter the lying body state.
    target->attribute[0] = 1;
    target->ClearEM();
    target->SetBodyState(MINI_BS_LIE);

    // Start the lying animation; the engine will handle the stand-up transition.
    if (ac && model)
        model->StartAni(deadB ? ac->s_fallenb : ac->s_fallen, 0);

    if (target == player) {
        target->state.ClearAIState();
        target->SetMovLock(0);
    } else {
        QueueDelayedRtn(target);
    }

    target->StartFaceAni("S_NEUTRAL", 1.0f, -1.0f);
    return true;
}
