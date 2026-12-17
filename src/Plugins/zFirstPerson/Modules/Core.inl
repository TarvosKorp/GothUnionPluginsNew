// zFirstPerson — direct first-person mode toggle for Gothic II Addon.
//
// Camera: after the native zCAICamera::DoAI runs, the camera vob is placed at
// the BIP01 HEAD, lifted and pushed forward (plus a neck-compensation term
// while looking down). Yaw follows a model bone (low-pass filtered): the root
// while moving, a configurable one in mobsi poses; pitch is driven by the
// mouse and clamped. The player's body is kept opaque while the head camera is
// active.
// Head: hidden only while this binding is active, re-hidden every frame (the
// engine re-attaches the head visual on armor changes), restored otherwise.
// Head attachments (anything at or below BIP01 HEAD) are hidden the same way,
// and in the native G2A soft-skin pass triangles rigidly bound to BIP01 HEAD
// and its child bones are degenerated in a temporary index buffer.

static bool g_nativeFirstPersonActive = false;

// ---------------------------------------------------------------------------
// Input hooks: the engine's GAME_LOOK and body turning
// ---------------------------------------------------------------------------
using GetStateHookFunction =
    float(__fastcall*)(zCInput_Win32*, void*, unsigned short);
using PCTurningsHookFunction =
    void(__fastcall*)(oCAIHuman*, void*, int);

static float g_lookKeyState = 0.0f;

// ---------------------------------------------------------------------------
// Mouse look: pitch, free look and lookback
// ---------------------------------------------------------------------------
static const float kMouseDegreesPerUnit = 0.6f;
// Normal (body-coupled) pitch: reduced by 20% (0.80x).
static const float kNormalPitchScale = 0.80f;
// Normal (body-coupled) idle horizontal turn boost: +30% (extra +0.30x on top of 1.0x).
static const float kNormalIdleTurnBoost = 0.30f;
// Free-look (overview / non-blacklisted states) yaw & pitch: reduced by 30% (0.70x).
static const float kFreeLookScale = 0.70f;

static const float kPitchMinDegrees = -85.0f;
static const float kPitchMaxDegrees = 85.0f;
static float g_pitchDegrees = 0.0f;

static const float kFreeYawMaxDegrees = 85.0f;
static const float kFreeYawReturnSpeed = 240.0f; // degrees per second
static const float kFreeYawSmoothTime = 0.05f;   // like the body yaw filter
static float g_freeYawDegrees = 0.0f;            // input target
static float g_freeYawSmoothed = 0.0f;           // applied to the camera

static const float kLookBackYawDegrees = 180.0f;
static const float kLookBackBackwardOffset = 25.0f;
static const float kLookStateTime = 0.25f; // blend in/out, seconds
static float g_lookWeight = 0.0f;

static const float kIdleSpeed = 4.0f;  // cm/s
static const float kMoveHoldSeconds = 0.06f;
static bool g_lastPlayerPositionValid = false;
static zVEC3 g_lastPlayerPosition;
static float g_speedReleaseSeconds = 0.0f; // time since the last fast frame
static float g_playerSpeed = 0.0f;

// Combat sticky lock: prevents brief frame drops of weaponMode/bodyState on
// melee hit impact from unlocking free-look mid-fight.
static const float kCombatLockHoldSeconds = 0.45f;
static float g_combatLockHoldTimer = 0.0f;

// Document screen detector (tracks when a document/book/map view opens via
// oCItem::UseItem / zCView::Open or zinput mouse/pause state).
static bool g_documentScreenActive = false;

// Menu options (section zFirtsPerson of Gothic.ini), see Plugin.d.
static bool g_pluginEnabled = true;

// Camera offsets.
static float g_cameraHeightOffset = 11.0f;
static float g_cameraForwardOffset = 3.0f;
static float g_horizontalFovDegrees = 120.0f;

// Near clip plane. Applied only after the option is stored in Gothic.ini;
// until then the engine value is kept.
static float g_nearClipZ = 5.0f;
static bool g_nearClipEnabled = false;

// Neck compensation while looking down.
static const float kNeckForwardStartPitch = 15.0f;
static const float kNeckForwardFullPitch = 75.0f;
static float g_neckForwardMaximum = 15.0f;

static const float kMillisecondsToSeconds = 0.001f;
static const float kMaximumFrameTime = 0.25f; // seconds
static const float kYawTime = 0.045f;

static const float kYawInfluenceMobsi = 1.0f;
static const float kYawInfluenceCombat = 0.0f;
static const float kYawInfluenceTime = 0.2f;
static const float kYawInfluenceMovementTime = 0.5f;

static float g_yawInfluenceMovement = 0.1f;
static const int kYawInfluenceMovementSteps = 9; // 0..80%, step 10%

static const char* const kMobsiParentNames[] = {
    "BIP01", "BIP01 PELVIS", "BIP01 SPINE", "BIP01 NECK", "BIP01 HEAD"
};
static const int kMobsiParentCount =
    sizeof(kMobsiParentNames) / sizeof(kMobsiParentNames[0]);
static int g_mobsiParent = 0;

static const float kYawBoneSignMinimum = 0.3f;

static const float kFovToleranceDegrees = 0.01f;
static const float kPiValue = 3.14159265358979f;

static bool MenuOwnsMouse() {
    return zCMenu::GetActive() != nullptr;
}

static bool LookKeyDown() {
    return g_lookKeyState > 0.5f;
}

static bool FullDialogIsActive(oCNpc* npc) {
    if (!npc)
        return false;
    if (oCInformationManager::GetInformationManager().HasFinished() == 0)
        return true;
    if (ogame &&
        ogame->array_view_visible[
            oCGame::GAME_VIEW_CONVERSATION] != 0)
        return true;
    return false;
}

static bool DialogIsActive(oCNpc* npc) {
    return FullDialogIsActive(npc);
}

static void SyncDialogFreeYaw(bool dialogActive, float deltaTime) {
    static bool wasDialogActive = false;
    if (dialogActive || wasDialogActive) {
        g_freeYawDegrees = 0.0f;
        if (!dialogActive && wasDialogActive) {
            g_freeYawSmoothed = 0.0f;
        } else if (deltaTime > 0.0f) {
            const float freeAlpha =
                1.0f - std::exp(-deltaTime / kFreeYawSmoothTime);
            g_freeYawSmoothed += (0.0f - g_freeYawSmoothed) * freeAlpha;
            if (std::fabs(g_freeYawSmoothed) < 0.01f)
                g_freeYawSmoothed = 0.0f;
        } else {
            g_freeYawSmoothed = 0.0f;
        }
    }
    wasDialogActive = dialogActive;
}


// Low-pass state of the horizontal yaw direction.
static bool g_yawValid = false;
static float g_yawX = 0.0f;
static float g_yawZ = 0.0f;
static float g_yawInfluence = g_yawInfluenceMovement;

// ---------------------------------------------------------------------------
// Dedicated Dialog Camera & Rotation State (isolated from normal FP & free-look)
// ---------------------------------------------------------------------------
static const float kDialogSensitivityScale = 0.5f;
static const float kDialogMaxAngleDegrees = 5.0f;
static const float kDialogPitchDownOffsetDegrees = 6.0f;
static const float kDialogSmoothTime = 0.14f;
static const float kDialogBlendTime = 0.45f;
static const float kDialogZoomFactor = 2.0f;

static float g_dialogYawTarget = 0.0f;
static float g_dialogYawSmoothed = 0.0f;
static float g_dialogPitchTarget = 0.0f;
static float g_dialogPitchSmoothed = 0.0f;
static float g_dialogBlend = 0.0f;
static oCNpc* g_dialogPartner = nullptr;
static bool g_wasInDialog = false;

static oCNpc* GetDialogPartner(oCNpc* npc) {
    if (!npc)
        return nullptr;

    oCNpc* partner = npc->GetTalkingWith();
    if (partner && partner != npc)
        return partner;

    oCNpc* focusNpc = npc->GetFocusNpc();
    if (focusNpc && focusNpc != npc)
        return focusNpc;

    zCAICamera* cam = zCAICamera::current;
    if (cam) {
        if (cam->target && cam->target != npc) {
            oCNpc* targetNpc =
                zDYNAMIC_CAST<oCNpc>(cam->target);
            if (targetNpc && targetNpc != npc)
                return targetNpc;
        }
        const int count = cam->targetVobList.GetNum();
        for (int i = 0; i < count; ++i) {
            zCVob* vob = cam->targetVobList[i];
            if (!vob || vob == npc)
                continue;
            oCNpc* listNpc =
                zDYNAMIC_CAST<oCNpc>(vob);
            if (listNpc && listNpc != npc)
                return listNpc;
        }
    }

    return nullptr;
}

static bool GetNpcHeadWorldPosition(
    oCNpc* targetNpc,
    zVEC3& outHeadPos)
{
    if (!targetNpc)
        return false;
    zCModel* model = targetNpc->GetModel();
    if (model) {
        zSTRING headName("BIP01 HEAD");
        zCModelNodeInst* headNode = model->SearchNode(headName);
        if (!headNode) {
            zSTRING altName("HEAD");
            headNode = model->SearchNode(altName);
        }
        if (headNode) {
            outHeadPos = targetNpc->GetTrafoModelNodeToWorld(headNode).GetTranslation();
            return true;
        }
    }
    const zVEC3 pos = targetNpc->GetPositionWorld();
    outHeadPos = pos + zVEC3(0.0f, 165.0f, 0.0f);
    return true;
}

static float SmoothStep01(float t) {
    if (t <= 0.0f) return 0.0f;
    if (t >= 1.0f) return 1.0f;
    return t * t * (3.0f - 2.0f * t);
}

static void ResetDialogCameraImmediate() {
    g_dialogYawTarget = 0.0f;
    g_dialogYawSmoothed = 0.0f;
    g_dialogPitchTarget = 0.0f;
    g_dialogPitchSmoothed = 0.0f;
    g_dialogBlend = 0.0f;
    g_dialogPartner = nullptr;
    g_wasInDialog = false;
}

static void UpdateDialogCameraState(
    oCNpc* npc,
    bool inDialog,
    float deltaTime)
{
    if (inDialog) {
        oCNpc* currentPartner = GetDialogPartner(npc);
        if (!g_wasInDialog) {
            g_dialogYawTarget = 0.0f;
            g_dialogYawSmoothed = 0.0f;
            g_dialogPitchTarget = 0.0f;
            g_dialogPitchSmoothed = 0.0f;
            g_dialogBlend = 0.0f;
            g_dialogPartner = currentPartner;
            g_freeYawDegrees = 0.0f;
            g_freeYawSmoothed = 0.0f;
            g_lookWeight = 0.0f;
        } else if (currentPartner) {
            g_dialogPartner = currentPartner;
        }

        if (zinput && !MenuOwnsMouse()) {
            float mx = 0.0f, my = 0.0f, mw = 0.0f;
            zinput->GetMousePos(mx, my, mw);
            const float stepScale = kMouseDegreesPerUnit * kDialogSensitivityScale;

            float nextYaw = g_dialogYawTarget - mx * stepScale;
            if (nextYaw < -kDialogMaxAngleDegrees) nextYaw = -kDialogMaxAngleDegrees;
            if (nextYaw > kDialogMaxAngleDegrees) nextYaw = kDialogMaxAngleDegrees;
            g_dialogYawTarget = nextYaw;

            float nextPitch = g_dialogPitchTarget + my * stepScale;
            if (nextPitch < -kDialogMaxAngleDegrees) nextPitch = -kDialogMaxAngleDegrees;
            if (nextPitch > kDialogMaxAngleDegrees) nextPitch = kDialogMaxAngleDegrees;
            g_dialogPitchTarget = nextPitch;
        }

        if (deltaTime <= 0.0f) {
            g_dialogYawSmoothed = g_dialogYawTarget;
            g_dialogPitchSmoothed = g_dialogPitchTarget;
            g_dialogBlend = 1.0f;
        } else {
            const float lookAlpha = 1.0f - std::exp(-deltaTime / kDialogSmoothTime);
            g_dialogYawSmoothed += (g_dialogYawTarget - g_dialogYawSmoothed) * lookAlpha;
            g_dialogPitchSmoothed += (g_dialogPitchTarget - g_dialogPitchSmoothed) * lookAlpha;

            const float blendAlpha = 1.0f - std::exp(-deltaTime / (kDialogBlendTime * 0.45f));
            g_dialogBlend += (1.0f - g_dialogBlend) * blendAlpha;
            if (g_dialogBlend > 0.999f) g_dialogBlend = 1.0f;
        }
        g_wasInDialog = true;
    } else {
        g_dialogPartner = nullptr;
        g_dialogYawTarget = 0.0f;
        if (g_wasInDialog || g_dialogBlend > 0.0f) {
            g_freeYawDegrees = 0.0f;
            g_freeYawSmoothed = 0.0f;
            g_lookWeight = 0.0f;
            if (deltaTime <= 0.0f) {
                ResetDialogCameraImmediate();
                g_yawValid = false;
            } else {
                const float lookAlpha = 1.0f - std::exp(-deltaTime / kDialogSmoothTime);
                g_dialogYawSmoothed += (0.0f - g_dialogYawSmoothed) * lookAlpha;
                g_dialogPitchSmoothed += (0.0f - g_dialogPitchSmoothed) * lookAlpha;

                const float exitAlpha = 1.0f - std::exp(-deltaTime / (kDialogBlendTime * 0.3f));
                g_dialogBlend += (0.0f - g_dialogBlend) * exitAlpha;
                if (g_dialogBlend < 0.005f) {
                    ResetDialogCameraImmediate();
                    g_yawValid = false;
                }
            }
        }
    }
}

static bool InventoryIsOpen(oCNpc* npc) {
    if (!npc)
        return false;
    if (npc->inventory2.IsOpen() != 0)
        return true;
    if (npc->openinventory != 0)
        return true;
    return npc->GetBodyState() == BS_INVENTORY;
}

// Detects reading a document / book / letter / map on screen.
// In Gothic II, when a document view (oCDocumentManager / zCView) opens,
// the hero returns to BS_STAND while the game is NOT paused, MenuOwnsMouse()
// is false, and either:
// 1. npc->interactItem is still set with ITM_CAT_DOCS, OR
// 2. The mouse cursor / zCView modal is active (zinput->GetMouseIdle() == 0 or
//    oCDocumentManager::GetDocumentManager() has an active document, or the
//    player's AI/turning is blocked by the document screen).
static bool MapDocumentIsOpen() {
    oCDocumentManager& manager =
        oCDocumentManager::GetDocumentManager();
    zCListSort<oCViewDocument>* node =
        manager.ListDocuments;
    for (int guard = 0; node && guard < 32; node = node->next, ++guard) {
        oCViewDocument* view = node->data;
        if (!view)
            continue;
        const zCClassDef* classDef = view->_GetClassDef();
        const char* className = classDef ? classDef->className.ToChar() : nullptr;
        if (className && std::strncmp(className, "oCViewDocument", 14) == 0)
            return true;
    }
    return false;
}

static bool DocumentIsOpen(oCNpc* npc) {
    if (!npc)
        return false;
    if (MapDocumentIsOpen())
        return true;
    if (npc->interactItem != nullptr &&
        npc->interactItem->mainflag == ITM_CAT_DOCS)
        return true;
    return g_documentScreenActive;
}

static bool ViewIsPaused(oCNpc* npc) {
    return MenuOwnsMouse() && !DialogIsActive(npc) && !DocumentIsOpen(npc);
}

static void UpdateMovementState(
    oCNpc* npc,
    float deltaTime)
{
    if (!npc || deltaTime <= 0.0f) {
        g_lastPlayerPositionValid = false;
        g_speedReleaseSeconds = kMoveHoldSeconds;
        g_playerSpeed = 0.0f;
        return;
    }
    const zVEC3 position = npc->GetPositionWorld();
    if (!g_lastPlayerPositionValid) {
        g_lastPlayerPosition = position;
        g_lastPlayerPositionValid = true;
        g_speedReleaseSeconds = kMoveHoldSeconds;
        g_playerSpeed = 0.0f;
        return;
    }
    const float dx = position[VX] - g_lastPlayerPosition[VX];
    const float dy = position[VY] - g_lastPlayerPosition[VY];
    const float dz = position[VZ] - g_lastPlayerPosition[VZ];
    g_lastPlayerPosition = position;
    g_playerSpeed = std::sqrt(dx * dx + dy * dy + dz * dz) / deltaTime;
    if (g_playerSpeed > kIdleSpeed)
        g_speedReleaseSeconds = 0.0f;
    else
        g_speedReleaseSeconds += deltaTime;
}

static bool PlayerIsMoving() {
    return g_playerSpeed > kIdleSpeed ||
        g_speedReleaseSeconds < kMoveHoldSeconds;
}

static bool PlayerIsRunning(oCNpc* npc) {
    if (g_playerSpeed <= kIdleSpeed)
        return false;
    oCAniCtrl_Human* anictrl = npc->GetAnictrl();
    return anictrl != nullptr &&
        anictrl->walkmode == ANI_WALKMODE_RUN;
}

static bool BodyStateIsCombat(int state) {
    switch (state) {
    case BS_AIMNEAR:
    case BS_AIMFAR:
    case BS_HIT:
    case BS_PARADE:
    case BS_CASTING:
        return true;
    default:
        return false;
    }
}

static bool BodyStateIsLocomotion(int state) {
    switch (state) {
    case BS_STAND:
    case BS_WALK:
    case BS_SNEAK:
    case BS_RUN:
    case BS_SPRINT:
    case BS_SWIM:
    case BS_CRAWL:
    case BS_DIVE:
    case BS_JUMP:
    case BS_CLIMB:
    case BS_FALL:
        return true;
    default:
        return false;
    }
}

// Reliable combat check: checks weaponMode, fullBodyState flags, bodyState,
// anictrl->weaponMode, and a sticky timer so a melee impact frame never
// momentarily drops out of combat mode.
static bool PlayerIsInCombat(oCNpc* npc, float deltaTime) {
    if (!npc)
        return false;

    const int weaponMode = npc->GetWeaponMode();
    const int bodyState = npc->GetBodyState();
    const int fullBodyState = npc->GetFullBodyState();

    // Check NPC weapon mode, combat body states, and weapon/combat bits in fullBodyState.
    const bool activeCombat =
        weaponMode != NPC_WEAPON_NONE ||
        BodyStateIsCombat(bodyState) ||
        BodyStateIsCombat(fullBodyState & 0x7F);

    if (activeCombat) {
        g_combatLockHoldTimer = kCombatLockHoldSeconds;
        return true;
    }

    if (g_combatLockHoldTimer > 0.0f) {
        if (deltaTime > 0.0f)
            g_combatLockHoldTimer -= deltaTime;
        if (g_combatLockHoldTimer > 0.0f)
            return true;
        g_combatLockHoldTimer = 0.0f;
    }

    return false;
}

// ---------------------------------------------------------------------------
// Input hooks
// ---------------------------------------------------------------------------
static float __fastcall Hooked_zCInput_GetState(
    zCInput_Win32* input, void* ignoredEdx, unsigned short key);
static auto s_hookGetState = Union::CreateHook(
    SIGNATURE_OF(&zCInput_Win32::GetState), &Hooked_zCInput_GetState, Union::HookType::Hook_Detours);
static float __fastcall Hooked_zCInput_GetState(
    zCInput_Win32* input, void* ignoredEdx, unsigned short key)
{
    const float value = ((GetStateHookFunction)s_hookGetState)(input, ignoredEdx, key);

    if (key == (unsigned short)GAME_LOOK) {
        g_lookKeyState = value;
        if (g_nativeFirstPersonActive &&
            !ViewIsPaused(player))
            return 0.0f;
    }
    else if (key == (unsigned short)GAME_LOOK_FP) {
        if (g_nativeFirstPersonActive &&
            !ViewIsPaused(player))
            return 0.0f;
    }
    return value;
}

// Tracks how many frames PC_Turnings has NOT been called while the game is
// unpaused, not in menu, not in inventory, not in dialogue, and player is in
// BS_STAND. When a document/book/map view is open on screen, Gothic's modal
// document handler intercepts input BEFORE oCAIHuman::PC_Turnings runs!
static int g_framesWithoutTurnings = 0;

static void __fastcall Hooked_oCAIHuman_PC_Turnings(oCAIHuman* self, void* ignoredEdx, int mode);
static auto s_hookPCTurnings = Union::CreateHook(
    SIGNATURE_OF(&oCAIHuman::PC_Turnings), &Hooked_oCAIHuman_PC_Turnings, Union::HookType::Hook_Detours);
static void __fastcall Hooked_oCAIHuman_PC_Turnings(
    oCAIHuman* self, void* ignoredEdx, int mode)
{
    if (self && self->npc && self->npc == player) {
        g_framesWithoutTurnings = 0;
        g_documentScreenActive = false;

        if (g_nativeFirstPersonActive) {
            oCNpc* npc = self->npc;
            const bool inCombat = PlayerIsInCombat(npc, 0.0f);
            if (!ViewIsPaused(npc) && LookKeyDown() &&
                g_playerSpeed <= kIdleSpeed &&
                !inCombat &&
                !DialogIsActive(npc) && !npc->IsDead())
            {
                return;
            }

            // Apply +30% horizontal turn sensitivity when standing still in
            // normal body-coupled mode (not moving, not free-looking, and not
            // viewing a map document where an external map plugin handles turning).
            if (!ViewIsPaused(npc) && !LookKeyDown() &&
                g_playerSpeed <= kIdleSpeed &&
                !DialogIsActive(npc) && !InventoryIsOpen(npc) &&
                !MapDocumentIsOpen() &&
                zinput)
            {
                float mx = 0.0f, my = 0.0f, mw = 0.0f;
                zinput->GetMousePos(mx, my, mw);
                if (mx != 0.0f) {
                    const float extraYaw =
                        mx * kMouseDegreesPerUnit * kNormalIdleTurnBoost;
                    npc->RotateWorldY(extraYaw);
                }
            }
        }
    }

    ((PCTurningsHookFunction)s_hookPCTurnings)(self, ignoredEdx, mode);
}

static void ResetViewState() {
    g_freeYawDegrees = 0.0f;
    g_freeYawSmoothed = 0.0f;
    ResetDialogCameraImmediate();
    g_lookWeight = 0.0f;
    g_lastPlayerPositionValid = false;
    g_speedReleaseSeconds = kMoveHoldSeconds;
    g_playerSpeed = 0.0f;
    g_combatLockHoldTimer = 0.0f;
    g_framesWithoutTurnings = 0;
    g_documentScreenActive = false;
}

// ---------------------------------------------------------------------------
// Runtime state monitor (Home key)
// ---------------------------------------------------------------------------
static bool g_monitorEnabled = false;
static bool g_homeKeyWasDown = false;
static FILE* g_monitorFile = nullptr;
static std::string g_lastMonitorSignature;
static float g_monitorElapsedSeconds = 0.0f;

static bool BuildMonitorLogPath(char* out, size_t size) {
    if (!out || size == 0)
        return false;
    out[0] = '\0';

    char modulePath[MAX_PATH] = {};
    HMODULE module = nullptr;
    if (::GetModuleHandleExA(
            GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
            GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCSTR>(&g_monitorFile), &module) &&
        module && ::GetModuleFileNameA(module, modulePath, MAX_PATH) > 0) {
        char* lastSlash = std::strrchr(modulePath, '\\');
        if (lastSlash)
            *(lastSlash + 1) = '\0';
        else
            modulePath[0] = '\0';
        std::snprintf(out, size, "%szFirstPerson.log", modulePath);
        return true;
    }

    std::snprintf(out, size, "Autorun\\zFirstPerson.log");
    return true;
}

static void OpenMonitorLog() {
    if (g_monitorFile)
        return;
    char path[MAX_PATH] = {};
    BuildMonitorLogPath(path, sizeof(path));
    g_monitorFile = std::fopen(path, "w");
    if (g_monitorFile) {
        std::fprintf(g_monitorFile,
            "zFirstPerson state monitor\n"
            "path: %s\n"
            "Home toggles the monitor. State changes and 0.5 s FP windows.\n",
            path);
        std::fflush(g_monitorFile);
    }
}

static void CloseMonitorLog() {
    if (g_monitorFile) {
        std::fclose(g_monitorFile);
        g_monitorFile = nullptr;
    }
}

static void WriteMonitorLine(const char* text) {
    if (!g_monitorFile || !text)
        return;
    std::fputs(text, g_monitorFile);
    std::fflush(g_monitorFile);
}

static void UpdateMonitorToggle() {
    const bool homeDown = (::GetAsyncKeyState(VK_HOME) & 0x8000) != 0;
    if (homeDown && !g_homeKeyWasDown) {
        g_monitorEnabled = !g_monitorEnabled;
        g_lastMonitorSignature.clear();
        WriteMonitorLine(g_monitorEnabled
            ? "==== monitor ON ====\n"
            : "==== monitor OFF ====\n");
    }
    g_homeKeyWasDown = homeDown;
}

static void MonitorLogFrame(oCNpc* npc) {
    if (!g_monitorEnabled || !g_monitorFile || !npc)
        return;

    const int bodyState = npc->GetBodyState();
    const int fullBodyState = npc->GetFullBodyState();
    const int weaponMode = npc->GetWeaponMode();
    const bool mobInteract = npc->interactMob != nullptr;
    const bool inventory = npc->openinventory != 0;
    const bool inventoryOpen = npc->inventory2.IsOpen() != 0;
    const bool dialog = npc->GetTalkingWith() != nullptr;
    const bool conversationView = ogame &&
        ogame->array_view_visible[
            oCGame::GAME_VIEW_CONVERSATION] != 0;
    const bool menu = MenuOwnsMouse();
    const bool paused = ogame &&
        ogame->IsOnPause();
    const bool dead = npc->IsDead() != 0;
    const zCAICamera* camera =
        zCAICamera::current;
    const bool dialogCam = camera && camera->dialogCam != nullptr;
    const bool cutscene = camera && camera->inCutsceneMode != 0;
    const char* rawCameraMode = camera ? camera->curcammode.ToChar() : nullptr;
    const char* cameraMode = rawCameraMode ? rawCameraMode : "-";

    char signature[256];
    std::snprintf(signature, sizeof(signature),
        "b=%d f=%d w=%d mob=%d inv=%d invopen=%d dlg=%d conv=%d "
        "menu=%d pause=%d dead=%d cam=%s dcam=%d cut=%d doc=%d",
        bodyState, fullBodyState, weaponMode, mobInteract ? 1 : 0,
        inventory ? 1 : 0, inventoryOpen ? 1 : 0, dialog ? 1 : 0,
        conversationView ? 1 : 0, menu ? 1 : 0, paused ? 1 : 0,
        dead ? 1 : 0, cameraMode, dialogCam ? 1 : 0, cutscene ? 1 : 0,
        g_documentScreenActive ? 1 : 0);
    if (g_lastMonitorSignature == signature)
        return;
    g_lastMonitorSignature = signature;

    const zSTRING stateName = npc->GetBodyStateName();
    const zSTRING modifierNames =
        npc->GetBodyStateModifierNames();
    char line[512];
    std::snprintf(line, sizeof(line),
        "[%8.2fs] body=%s(%d) full=0x%X mods=%s | weapon=%d mob=%d "
        "inv=%d invopen=%d talk=%d conv=%d menu=%d pause=%d dead=%d doc=%d | "
        "cam=%s dcam=%d cut=%d\n",
        (double)g_monitorElapsedSeconds, stateName.ToChar(), bodyState,
        (unsigned int)fullBodyState, modifierNames.ToChar(),
        weaponMode, mobInteract ? 1 : 0, inventory ? 1 : 0,
        inventoryOpen ? 1 : 0, dialog ? 1 : 0, conversationView ? 1 : 0,
        menu ? 1 : 0, paused ? 1 : 0, dead ? 1 : 0,
        g_documentScreenActive ? 1 : 0, cameraMode,
        dialogCam ? 1 : 0, cutscene ? 1 : 0);
    WriteMonitorLine(line);
}

// ---------------------------------------------------------------------------
// Mouse & View Input
// ---------------------------------------------------------------------------
static void UpdateViewInput(
    oCNpc* npc,
    float deltaTime)
{
    if (!npc)
        return;
    UpdateMovementState(npc, deltaTime);

    const bool inDialog = DialogIsActive(npc);
    const bool inInventory = InventoryIsOpen(npc);
    SyncDialogFreeYaw(inDialog, deltaTime);
    UpdateDialogCameraState(npc, inDialog, deltaTime);
    if (inDialog || g_dialogBlend > 0.0f) {
        g_lookWeight = 0.0f;
        if (inDialog)
            return;
    }

    // Detect when a document/book/map screen is open:
    // While in BS_STAND without menu, inventory, dialogue, or pause,
    // Gothic normally calls oCAIHuman::PC_Turnings every single frame.
    // When a document view opens on screen, PC_Turnings stops being called
    // while the hero stays in BS_STAND.
    ++g_framesWithoutTurnings;
    if (!MenuOwnsMouse() && !inDialog && !inInventory &&
        !npc->IsDead() && npc->interactMob == nullptr &&
        npc->GetWeaponMode() == NPC_WEAPON_NONE &&
        npc->GetBodyState() == BS_STAND &&
        g_framesWithoutTurnings >= 2)
    {
        g_documentScreenActive = true;
    }
    else if (MenuOwnsMouse() || inDialog || inInventory ||
        npc->GetBodyState() != BS_STAND)
    {
        g_documentScreenActive = false;
    }

    const bool inMapView = MapDocumentIsOpen();
    const bool inDocument = DocumentIsOpen(npc);
    if (inMapView) {
        g_freeYawDegrees = 0.0f;
        g_freeYawSmoothed = 0.0f;
    }

    if (ViewIsPaused(npc)) {
        g_lookKeyState = 0.0f;
        return;
    }
    if (!zinput)
        return;

    float mouseX = 0.0f;
    float mouseY = 0.0f;
    float mouseWheel = 0.0f;
    zinput->GetMousePos(mouseX, mouseY, mouseWheel);

    const bool lookTarget =
        !inDialog && !inInventory && !inDocument &&
        LookKeyDown() && PlayerIsRunning(npc);
    if (deltaTime <= 0.0f) {
        g_lookWeight = lookTarget ? 1.0f : 0.0f;
    }
    else {
        const float lookAlpha = 1.0f - std::exp(-deltaTime / kLookStateTime);
        g_lookWeight += ((lookTarget ? 1.0f : 0.0f) - g_lookWeight) * lookAlpha;
        if (g_lookWeight < 1e-3f)
            g_lookWeight = 0.0f;
    }

    const bool moving = PlayerIsMoving();
    const int bodyState = npc->GetBodyState();
    const bool pickup = bodyState == BS_TAKEITEM;
    const bool interfacePause = ogame &&
        ogame->IsOnPause();
    const bool inCombat = PlayerIsInCombat(npc, deltaTime);

    // Free look is unlocked in:
    // - Dialogue (both while speaking and while silent/waiting for choice)
    // - Inventory
    // - Reading documents / books / maps
    // - Any non-blacklisted state (mobsi, sitting, casting, etc.)
    // - Holding R at rest outside combat
    // Free look stays locked during combat (with sticky hold across hit frames)
    // or during normal locomotion/pickup.
    const bool freeLookBlacklisted = inDialog || inCombat ||
        (!inInventory && !inDocument && !interfacePause &&
         (BodyStateIsLocomotion(bodyState) || pickup));
    const bool manualLook = LookKeyDown() && !moving && !inCombat &&
        !inDialog && !npc->IsDead();
    const bool freeLook = !inDialog && g_lookWeight <= 0.0f &&
        (manualLook || !freeLookBlacklisted);

    // Sensitivity rules:
    // - Normal mode (body-coupled): pitch = 0.80x (-20%).
    // - Free-look / overview modes (including inventory, dialogue, documents,
    //   mobsi, manual look): both pitch and yaw = 0.70x (-30%), with NO
    //   artificial inventory slowdown!
    const float pitchScale = freeLook ? kFreeLookScale : kNormalPitchScale;
    float next = g_pitchDegrees + mouseY * kMouseDegreesPerUnit * pitchScale;
    if (next < kPitchMinDegrees) next = kPitchMinDegrees;
    if (next > kPitchMaxDegrees) next = kPitchMaxDegrees;
    g_pitchDegrees = next;

    if (freeLook) {
        float yaw =
            g_freeYawDegrees - mouseX * kMouseDegreesPerUnit * kFreeLookScale;
        if (yaw < -kFreeYawMaxDegrees) yaw = -kFreeYawMaxDegrees;
        if (yaw > kFreeYawMaxDegrees) yaw = kFreeYawMaxDegrees;
        g_freeYawDegrees = yaw;
    }
    else if (g_freeYawDegrees != 0.0f && deltaTime > 0.0f) {
        const float step = kFreeYawReturnSpeed * deltaTime;
        if (g_freeYawDegrees > 0.0f)
            g_freeYawDegrees = g_freeYawDegrees > step
                ? g_freeYawDegrees - step : 0.0f;
        else
            g_freeYawDegrees = g_freeYawDegrees < -step
                ? g_freeYawDegrees + step : 0.0f;
    }

    if (deltaTime <= 0.0f) {
        g_freeYawSmoothed = g_freeYawDegrees;
    }
    else {
        const float freeAlpha =
            1.0f - std::exp(-deltaTime / kFreeYawSmoothTime);
        g_freeYawSmoothed +=
            (g_freeYawDegrees - g_freeYawSmoothed) * freeAlpha;
        if (g_freeYawDegrees == 0.0f &&
            std::fabs(g_freeYawSmoothed) < 0.01f)
            g_freeYawSmoothed = 0.0f;
    }
}

static float ComputeNeckFactor() {
    const float range = kNeckForwardFullPitch - kNeckForwardStartPitch;
    float linear = (g_pitchDegrees - kNeckForwardStartPitch) / range;
    if (linear < 0.0f) linear = 0.0f;
    if (linear > 1.0f) linear = 1.0f;
    return linear * linear * (3.0f - 2.0f * linear);
}

// ---------------------------------------------------------------------------
// Near clip plane & Field of view
// ---------------------------------------------------------------------------
struct NearClipState {
    zCCamera* camera = nullptr;
    float original = 0.0f;
};
static NearClipState g_nearClip;

static void SetNearClip(zCCamera* camera, float z) {
    camera->nearClipZ = z;
    camera->UpdateProjectionMatrix();
    camera->SetUpFrustum();
}

static void RestoreNearClip() {
    if (g_nearClip.camera && ogame &&
        ogame->camera == g_nearClip.camera)
        SetNearClip(g_nearClip.camera, g_nearClip.original);
    g_nearClip = NearClipState();
}

static void UpdateNearClip(bool apply) {
    if (!apply || !g_nearClipEnabled) {
        RestoreNearClip();
        return;
    }
    zCCamera* camera =
        ogame ? ogame->camera : nullptr;
    if (!camera)
        return;
    if (g_nearClip.camera != camera) {
        RestoreNearClip();
        g_nearClip.original = camera->nearClipZ;
        g_nearClip.camera = camera;
    }
    if (camera->nearClipZ != g_nearClipZ)
        SetNearClip(camera, g_nearClipZ);
}

struct FovState {
    zCCamera* camera = nullptr;
    float originalH = 0.0f;
    float originalV = 0.0f;
};
static FovState g_fov;

static void RestoreFov() {
    if (g_fov.camera &&
        ogame &&
        ogame->camera == g_fov.camera)
        g_fov.camera->SetFOV(g_fov.originalH, g_fov.originalV);
    g_fov = FovState();
}

static void UpdateFov(bool apply) {
    if (!apply) {
        RestoreFov();
        return;
    }
    zCCamera* camera =
        ogame ? ogame->camera : nullptr;
    if (!camera)
        return;

    if (g_fov.camera != camera) {
        RestoreFov();
        camera->GetFOV(g_fov.originalH, g_fov.originalV);
        if (!std::isfinite(g_fov.originalH) || !std::isfinite(g_fov.originalV)) {
            g_fov = FovState();
            return;
        }
        g_fov.camera = camera;
    }

    const float dialogZoomWeight = (apply && player)
        ? SmoothStep01(g_dialogBlend)
        : 0.0f;
    const float zoomScale = 1.0f + (kDialogZoomFactor - 1.0f) * dialogZoomWeight;
    const float width = camera->vpData.xdimFloat;
    const float height = camera->vpData.ydimFloat;
    const float aspect = (width > 0.0f && height > 0.0f) ? width / height : 4.0f / 3.0f;
    const float baseH = g_horizontalFovDegrees / zoomScale;
    const float targetH = baseH < 5.0f ? 5.0f : baseH;
    const float targetV = 2.0f *
        std::atan(std::tan(targetH * 0.5f * kPiValue / 180.0f) / aspect) *
        180.0f / kPiValue;

    float currentH = 0.0f;
    float currentV = 0.0f;
    camera->GetFOV(currentH, currentV);
    if (std::fabs(currentH - targetH) > kFovToleranceDegrees ||
        std::fabs(currentV - targetV) > kFovToleranceDegrees)
        camera->SetFOV(targetH, targetV);
}

// ---------------------------------------------------------------------------
// Head visibility & hierarchy helpers (strictly BIP01 HEAD + child bones)
// ---------------------------------------------------------------------------
struct HeadState {
    zCModel* model = nullptr;
    zCModelNodeInst* node = nullptr;
    zCModelNodeInst* rootNode = nullptr;
    zCModelNodeInst* yawBones[kMobsiParentCount] = {};
    bool yawBoneFlip[kMobsiParentCount] = {};
    bool yawBoneFlipValid[kMobsiParentCount] = {};
    zCVisual* savedVisual = nullptr;
};
static HeadState g_head;

static bool NormalizeHorizontal(zVEC3& direction) {
    direction[VY] = 0.0f;
    const float length = std::sqrt(
        direction[VX] * direction[VX] + direction[VZ] * direction[VZ]);
    if (length < 0.2f)
        return false;
    direction[VX] /= length;
    direction[VZ] /= length;
    return true;
}

static bool RootYawForward(
    oCNpc* npc,
    zVEC3& forward)
{
    if (!g_head.rootNode)
        return false;
    const zVEC3 at =
        npc->GetTrafoModelNodeToWorld(g_head.rootNode).GetAtVector();
    forward = zVEC3(at[VZ], 0.0f, -at[VX]);
    return NormalizeHorizontal(forward);
}

struct HiddenAttachment {
    zCVob* vob;
    bool originalVisibility;
};
static std::vector<HiddenAttachment> g_hiddenAttachments;

static void ReleaseSavedHeadVisual() {
    if (g_head.savedVisual)
        g_head.savedVisual->Release();
    g_head.savedVisual = nullptr;
}

static void RestoreHiddenAttachments() {
    for (const HiddenAttachment& hidden : g_hiddenAttachments) {
        hidden.vob->showVisual = hidden.originalVisibility ? 1 : 0;
        hidden.vob->Release();
    }
    g_hiddenAttachments.clear();
}

static bool IsNodeAtOrBelow(
    zCModelNodeInst* candidate,
    zCModelNodeInst* ancestor)
{
    if (!candidate || !ancestor)
        return false;
    for (int depth = 0; candidate && depth < 128; ++depth) {
        if (candidate == ancestor)
            return true;
        candidate = candidate->parentNode;
    }
    return false;
}

static bool IsHeadSubtreeNode(zCModelNodeInst* node) {
    return node && g_head.node && IsNodeAtOrBelow(node, g_head.node);
}

static zCModel::zTMdl_NodeVobAttachment* FindAttachment(
    zCModel* model,
    zCVob* vob)
{
    const int count = model->attachedVobList.GetNumInList();
    for (int index = 0; index < count; ++index) {
        zCModel::zTMdl_NodeVobAttachment& attachment =
            model->attachedVobList[index];
        if (attachment.vob == vob)
            return &attachment;
    }
    return nullptr;
}

static void HideHeadAttachments(zCModel* model) {
    for (size_t index = 0; index < g_hiddenAttachments.size();) {
        HiddenAttachment& hidden = g_hiddenAttachments[index];
        zCModel::zTMdl_NodeVobAttachment* attachment =
            FindAttachment(model, hidden.vob);
        if (attachment && IsHeadSubtreeNode(attachment->mnode)) {
            ++index;
            continue;
        }
        hidden.vob->showVisual = hidden.originalVisibility ? 1 : 0;
        hidden.vob->Release();
        g_hiddenAttachments.erase(g_hiddenAttachments.begin() + index);
    }

    const int count = model->attachedVobList.GetNumInList();
    for (int index = 0; index < count; ++index) {
        zCModel::zTMdl_NodeVobAttachment& attachment =
            model->attachedVobList[index];
        if (!attachment.vob || !IsHeadSubtreeNode(attachment.mnode))
            continue;

        bool known = false;
        for (const HiddenAttachment& hidden : g_hiddenAttachments) {
            if (hidden.vob == attachment.vob) {
                known = true;
                break;
            }
        }
        if (!known) {
            g_hiddenAttachments.push_back(
                { attachment.vob, attachment.vob->showVisual != 0 });
            attachment.vob->AddRef();
        }
        attachment.vob->showVisual = 0;
    }
}

static void ResetHeadState() {
    RestoreFov();
    RestoreNearClip();
    RestoreHiddenAttachments();
    ReleaseSavedHeadVisual();
    g_head = HeadState();
}

static void RefreshMobsiParentNodes(
    zCModel* model,
    oCNpc* npc)
{
    for (int index = 0; index < kMobsiParentCount; ++index) {
        g_head.yawBones[index] = nullptr;
        g_head.yawBoneFlip[index] = false;
        g_head.yawBoneFlipValid[index] = false;
    }
    if (!model)
        return;
    for (int index = 0; index < kMobsiParentCount; ++index) {
        zSTRING name(kMobsiParentNames[index]);
        g_head.yawBones[index] = model->SearchNode(name);
    }

    if (!npc || npc->interactMob)
        return;
    zVEC3 rootForward;
    if (!RootYawForward(npc, rootForward))
        return;
    for (int index = 1; index < kMobsiParentCount; ++index) {
        zCModelNodeInst* node = g_head.yawBones[index];
        if (!node)
            continue;
        const zVEC3 at =
            npc->GetTrafoModelNodeToWorld(node).GetAtVector();
        zVEC3 forward(at[VX], 0.0f, at[VZ]);
        if (!NormalizeHorizontal(forward))
            continue;
        const float dot =
            forward[VX] * rootForward[VX] +
            forward[VZ] * rootForward[VZ];
        if (std::fabs(dot) < kYawBoneSignMinimum)
            continue;
        g_head.yawBoneFlip[index] = dot < 0.0f;
        g_head.yawBoneFlipValid[index] = true;
    }
}

static void UpdateHeadVisibility(bool hide, oCNpc* npc) {
    zCModel* model = npc ? npc->GetModel() : nullptr;
    if (model && model == g_head.model && g_head.node) {
        bool found = false;
        for (int i = 0; i < model->nodeList.GetNum(); ++i)
            if (model->nodeList[i] == g_head.node) { found = true; break; }
        if (!found) ResetHeadState();
    }
    if (model != g_head.model) {
        ResetHeadState();
        g_head.model = model;
        if (model) {
            zSTRING headName("BIP01 HEAD");
            g_head.node = model->SearchNode(headName);
            if (!g_head.node && zoptions) {
                zSTRING other = zoptions->ReadString("zFirtsPerson", "FPAltHead", "HEAD");
                if (other.ToChar() && *other.ToChar()) g_head.node = model->SearchNode(other);
            }
            zSTRING rootName("BIP01");
            g_head.rootNode = model->SearchNode(rootName);
            RefreshMobsiParentNodes(model, npc);
        }
    }
    if (!g_head.model || !g_head.node)
        return;

    if (hide) {
        zCVisual* current = g_head.node->nodeVisual;
        if (current) {
            if (current != g_head.savedVisual) {
                current->AddRef();
                ReleaseSavedHeadVisual();
                g_head.savedVisual = current;
            }
            g_head.model->SetNodeVisual(g_head.node, nullptr, 0);
        }
        HideHeadAttachments(g_head.model);
    }
    else {
        if (g_head.savedVisual) {
            if (g_head.node->nodeVisual == nullptr)
                g_head.model->SetNodeVisual(g_head.node, g_head.savedVisual, 0);
            ReleaseSavedHeadVisual();
        }
        RestoreHiddenAttachments();
    }
}

// ---------------------------------------------------------------------------
// Camera binding
// ---------------------------------------------------------------------------
static bool CanBindHeadCamera(
    zCAICamera* camera,
    zCVob* hostVob)
{
    if (!g_nativeFirstPersonActive || !camera || !player)
        return false;
    if (camera != zCAICamera::current)
        return false;
    if (camera->camVob != hostVob || !camera->camVob)
        return false;
    if (camera->target != player &&
        !DialogIsActive(player))
        return false;
    if (camera->inCutsceneMode || camera->dialogCam != nullptr)
        return false;
    const char* mode = camera->curcammode.ToChar();
    if (!mode || std::strcmp(mode, "CAMMODFIRSTPERSON") != 0)
        return false;
    return true;
}

struct BodyAlphaState {
    oCNpc* npc = nullptr;
    int savedShowVisual = 0;
    int savedAlphaEnabled = 0;
    float savedAlpha = 1.0f;
    int savedModelVisible = 0;
    int savedHandsOnly = 0;
};
static BodyAlphaState g_bodyAlpha;

static void ForceBodyVisible(oCNpc* npc) {
    if (!npc)
        return;
    npc->showVisual = 1;
    npc->visualAlphaEnabled = 0;
    npc->visualAlpha = 1.0f;
    zCModel* model = npc->GetModel();
    if (model) {
        model->isVisible = 1;
        model->m_bDrawHandVisualsOnly = 0;
    }
}

static void UpdateBodyAlpha(bool bind, oCNpc* npc) {
    if (bind && npc) {
        if (g_bodyAlpha.npc != npc) {
            g_bodyAlpha.npc = npc;
            g_bodyAlpha.savedShowVisual = npc->showVisual ? 1 : 0;
            g_bodyAlpha.savedAlphaEnabled = npc->visualAlphaEnabled ? 1 : 0;
            g_bodyAlpha.savedAlpha = npc->visualAlpha;
            zCModel* model = npc->GetModel();
            g_bodyAlpha.savedModelVisible =
                (model && model->isVisible) ? 1 : 0;
            g_bodyAlpha.savedHandsOnly =
                (model && model->m_bDrawHandVisualsOnly) ? 1 : 0;
        }
        ForceBodyVisible(npc);
        return;
    }
    if (g_bodyAlpha.npc) {
        if (g_bodyAlpha.npc == npc) {
            npc->showVisual = g_bodyAlpha.savedShowVisual ? 1 : 0;
            npc->visualAlphaEnabled =
                g_bodyAlpha.savedAlphaEnabled ? 1 : 0;
            npc->visualAlpha = g_bodyAlpha.savedAlpha;
            zCModel* model = npc->GetModel();
            if (model) {
                model->isVisible = g_bodyAlpha.savedModelVisible ? 1 : 0;
                model->m_bDrawHandVisualsOnly =
                    g_bodyAlpha.savedHandsOnly ? 1 : 0;
            }
        }
        g_bodyAlpha.npc = nullptr;
    }
}

// ---------------------------------------------------------------------------
