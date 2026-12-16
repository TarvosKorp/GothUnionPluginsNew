// Delay the return to daily routine until the NPC has completed its stand-up
// animation. Clearing the AI state too early makes the engine snap the NPC upright.

struct MiniDelayedRtn {
    oCNpc* npc;
    int age;
#if ENGINE == Engine_G1
    int wasDefeatedBySc;
#endif
};

static const int MINI_RTN_MIN_FRAMES = 20;
#if ENGINE == Engine_G1
static const int MINI_RTN_TIMEOUT = 1800;
#else
static const int MINI_RTN_TIMEOUT = 600;
#endif
static const int MINI_MAX_DELAYED = 16;

static MiniDelayedRtn g_delayedRtns[MINI_MAX_DELAYED];
static int g_delayedCount = 0;

static void QueueDelayedRtn(oCNpc* npc) {
    for (int i = 0; i < g_delayedCount; i++) {
        if (g_delayedRtns[i].npc == npc) {
            g_delayedRtns[i].age = 0;
#if ENGINE == Engine_G1
            g_delayedRtns[i].wasDefeatedBySc = npc->aiscriptvars[MINI_AIV_WASDEFEATEDBYSC];
#endif
            return;
        }
    }

    if (g_delayedCount >= MINI_MAX_DELAYED)
        return;

    g_delayedRtns[g_delayedCount].npc = npc;
    g_delayedRtns[g_delayedCount].age = 0;
#if ENGINE == Engine_G1
    g_delayedRtns[g_delayedCount].wasDefeatedBySc = npc->aiscriptvars[MINI_AIV_WASDEFEATEDBYSC];
#endif
    g_delayedCount++;
}

static void RemoveDelayed(int index) {
    g_delayedRtns[index] = g_delayedRtns[g_delayedCount - 1];
    g_delayedCount--;
}

static void ProcessDelayedRtns() {
    for (int i = 0; i < g_delayedCount;) {
        oCNpc* npc = g_delayedRtns[i].npc;

        if (!npc || npc->attribute[0] <= 0) {
            RemoveDelayed(i);
            continue;
        }

        int age = ++g_delayedRtns[i].age;
#if ENGINE == Engine_G1
        int oldWasDefeatedBySc = g_delayedRtns[i].wasDefeatedBySc;
#endif

        oCAniCtrl_Human* ac = npc->anictrl;
        bool risen = ac && !ac->IsFallen() && ac->IsStanding();

        if (age < MINI_RTN_MIN_FRAMES || (!risen && age < MINI_RTN_TIMEOUT)) {
            i++;
            continue;
        }

        RemoveDelayed(i);
        npc->state.ClearAIState();
#if ENGINE == Engine_G1
        npc->aiscriptvars[MINI_AIV_WASDEFEATEDBYSC] = oldWasDefeatedBySc;
#endif
        npc->state.StartRtnState(1);
    }
}
