static float YawInfluenceTarget(oCNpc* npc) {
    if (npc->interactMob)
        return kYawInfluenceMobsi;
    if (npc->GetWeaponMode() != NPC_WEAPON_NONE ||
        g_combatLockHoldTimer > 0.0f)
        return kYawInfluenceCombat;
    return g_yawInfluenceMovement;
}

static float YawInfluenceTime(oCNpc* npc) {
    if (npc->interactMob)
        return kYawInfluenceTime;
    if (npc->GetWeaponMode() != NPC_WEAPON_NONE ||
        g_combatLockHoldTimer > 0.0f)
        return kYawInfluenceTime;
    return kYawInfluenceMovementTime;
}

static bool BoneYawForward(
    oCNpc* npc,
    zCModelNodeInst* node,
    int index,
    zVEC3& forward)
{
    if (!node)
        return false;
    if (index < 0 || index >= kMobsiParentCount)
        index = 0;
    if (index == 0 || node == g_head.rootNode)
        return RootYawForward(npc, forward);

    const zVEC3 at =
        npc->GetTrafoModelNodeToWorld(node).GetAtVector();
    forward = zVEC3(at[VX], 0.0f, at[VZ]);
    if (!NormalizeHorizontal(forward))
        return false;

    if (!g_head.yawBoneFlipValid[index]) {
        zVEC3 rootForward;
        if (RootYawForward(npc, rootForward)) {
            const float dot =
                forward[VX] * rootForward[VX] +
                forward[VZ] * rootForward[VZ];
            if (std::fabs(dot) >= kYawBoneSignMinimum) {
                g_head.yawBoneFlip[index] = dot < 0.0f;
                g_head.yawBoneFlipValid[index] = true;
            }
        }
    }
    if (g_head.yawBoneFlip[index]) {
        forward[VX] = -forward[VX];
        forward[VZ] = -forward[VZ];
    }
    return true;
}

static float FrameDeltaTime() {
    if (ztimer == nullptr)
        return 0.0f;
    const float frameTime = ztimer->frameTimeFloat;
    if (!std::isfinite(frameTime) || frameTime <= 0.0f)
        return 0.0f;
    const float seconds = frameTime * kMillisecondsToSeconds;
    return seconds < kMaximumFrameTime ? seconds : kMaximumFrameTime;
}

static zVEC3 ComputeCameraBasePosition(
    const zVEC3& headPos)
{
    return headPos + zVEC3(0.0f, g_cameraHeightOffset, 0.0f);
}

static const float kFinishLeadInVelocity = 10000.0f;

static void FinishCameraLeadIn(zCAICamera* camera) {
    if (camera->veloTrans < kFinishLeadInVelocity)
        camera->veloTrans = kFinishLeadInVelocity;
    if (camera->veloRot < kFinishLeadInVelocity)
        camera->veloRot = kFinishLeadInVelocity;
}

static void ApplyHeadCamera(
    zCAICamera* camera,
    zCVob* hostVob)
{
    oCNpc* npc = player;
    if (camera != zCAICamera::current) return;
    g_fpPose.owner = nullptr;
    const bool bind = CanBindHeadCamera(camera, hostVob);

    UpdateHeadVisibility(bind, npc);
    UpdateBodyAlpha(bind, npc);
    UpdateFov(bind);
    UpdateNearClip(bind);
    if (!bind || !g_head.node) {
        g_yawValid = false;
        ResetViewState();
        return;
    }

    FinishCameraLeadIn(camera);

    const float deltaTime = FrameDeltaTime();
    UpdateViewInput(npc, deltaTime);

    zVEC3 forward;
    zCVob* camVob = camera->camVob;
    zMAT4 cameraWorld = camVob->trafoObjToWorld;

    const zMAT4 headWorld =
        npc->GetTrafoModelNodeToWorld(g_head.node);
    const zVEC3 headPos = headWorld.GetTranslation();

    const bool useMobsiBone =
        npc->interactMob && g_head.yawBones[g_mobsiParent] != nullptr;
    zCModelNodeInst* yawBone =
        useMobsiBone ? g_head.yawBones[g_mobsiParent] : g_head.rootNode;
    const int yawBoneIndex = useMobsiBone ? g_mobsiParent : 0;
    if (!BoneYawForward(npc, yawBone, yawBoneIndex, forward))
        forward = npc->GetAtVectorWorld();
    forward[VY] = 0.0f;
    float forwardLen = std::sqrt(
        forward[VX] * forward[VX] + forward[VZ] * forward[VZ]);
    if (forwardLen < 0.2f) {
        forward = npc->GetAtVectorWorld();
        forward[VY] = 0.0f;
        forwardLen = std::sqrt(
            forward[VX] * forward[VX] + forward[VZ] * forward[VZ]);
        if (forwardLen < 1e-6f)
            return;
    }
    forward[VX] /= forwardLen;
    forward[VZ] /= forwardLen;

    const float yawTarget = YawInfluenceTarget(npc);
    if (!g_yawValid || deltaTime <= 0.0f) {
        g_yawInfluence = yawTarget;
    }
    else {
        const float influenceAlpha =
            1.0f - std::exp(-deltaTime / YawInfluenceTime(npc));
        g_yawInfluence += (yawTarget - g_yawInfluence) * influenceAlpha;
    }
    if (g_yawInfluence < 1.0f) {
        zVEC3 bodyForward = npc->GetAtVectorWorld();
        bodyForward[VY] = 0.0f;
        const float bodyLen = std::sqrt(
            bodyForward[VX] * bodyForward[VX] +
            bodyForward[VZ] * bodyForward[VZ]);
        if (bodyLen > 1e-6f) {
            const float bx = bodyForward[VX] / bodyLen;
            const float bz = bodyForward[VZ] / bodyLen;
            const float mx = bx + (forward[VX] - bx) * g_yawInfluence;
            const float mz = bz + (forward[VZ] - bz) * g_yawInfluence;
            const float mLen = std::sqrt(mx * mx + mz * mz);
            if (mLen > 1e-6f) {
                forward[VX] = mx / mLen;
                forward[VZ] = mz / mLen;
            }
        }
    }

    if (!g_yawValid || deltaTime <= 0.0f) {
        g_yawX = forward[VX];
        g_yawZ = forward[VZ];
        g_yawValid = true;
    } else {
        const float yawAlpha = 1.0f - std::exp(-deltaTime / kYawTime);
        g_yawX += (forward[VX] - g_yawX) * yawAlpha;
        g_yawZ += (forward[VZ] - g_yawZ) * yawAlpha;
    }
    const float smoothedLen = std::sqrt(g_yawX * g_yawX + g_yawZ * g_yawZ);
    if (smoothedLen < 1e-6f) {
        g_yawValid = false;
        return;
    }
    forward = zVEC3(
        g_yawX / smoothedLen, 0.0f, g_yawZ / smoothedLen);

    const zVEC3 basePos = ComputeCameraBasePosition(headPos);
    const float dialogBlend = SmoothStep01(g_dialogBlend);

    zVEC3 fpForward = forward;
    const float viewYawDegrees =
        g_freeYawSmoothed + kLookBackYawDegrees * g_lookWeight;
    if (viewYawDegrees != 0.0f) {
        const float turn = viewYawDegrees * kPiValue / 180.0f;
        const float turnCs = std::cos(turn);
        const float turnSn = std::sin(turn);
        fpForward = zVEC3(
            fpForward[VX] * turnCs - fpForward[VZ] * turnSn,
            0.0f,
            fpForward[VX] * turnSn + fpForward[VZ] * turnCs);
    }
    const float fpForwardDistance =
        g_cameraForwardOffset + g_neckForwardMaximum * ComputeNeckFactor() +
        kLookBackBackwardOffset * g_lookWeight;
    const zVEC3 fpEyePos =
        basePos + fpForward * zVEC3(fpForwardDistance);

    const zVEC3 fpRight(fpForward[VZ], 0.0f, -fpForward[VX]);
    const float radians = g_pitchDegrees * kPiValue / 180.0f;
    const float cs = std::cos(radians);
    const float sn = std::sin(radians);
    const zVEC3 fpAt(
        fpForward[VX] * cs,
        -sn,
        fpForward[VZ] * cs);
    const zVEC3 fpUp(
        fpForward[VX] * sn,
        cs,
        fpForward[VZ] * sn);

    zVEC3 eyePos = fpEyePos;
    zVEC3 at = fpAt;
    zVEC3 up = fpUp;
    zVEC3 right = fpRight;
    forward = fpForward;

    if (dialogBlend > 0.0f) {
        oCNpc* partner = GetDialogPartner(npc);
        if (!partner)
            partner = g_dialogPartner;

        zVEC3 partnerHead;
        zVEC3 aimDir = fpForward;
        if (partner && GetNpcHeadWorldPosition(partner, partnerHead)) {
            const zVEC3 toPartnerHead = partnerHead - fpEyePos;
            const float dist = std::sqrt(
                toPartnerHead[VX] * toPartnerHead[VX] +
                toPartnerHead[VY] * toPartnerHead[VY] +
                toPartnerHead[VZ] * toPartnerHead[VZ]);
            if (dist > 1e-4f) {
                aimDir = zVEC3(
                    toPartnerHead[VX] / dist,
                    toPartnerHead[VY] / dist,
                    toPartnerHead[VZ] / dist);
            }
        }

        zVEC3 aimHoriz(aimDir[VX], 0.0f, aimDir[VZ]);
        const float ahLen = std::sqrt(
            aimHoriz[VX] * aimHoriz[VX] + aimHoriz[VZ] * aimHoriz[VZ]);
        if (ahLen > 1e-5f) {
            aimHoriz[VX] /= ahLen;
            aimHoriz[VZ] /= ahLen;
        } else {
            aimHoriz = fpForward;
        }

        const float dYawRad = g_dialogYawSmoothed * kPiValue / 180.0f;
        const float dyCs = std::cos(dYawRad);
        const float dySn = std::sin(dYawRad);
        zVEC3 dlgForward(
            aimHoriz[VX] * dyCs - aimHoriz[VZ] * dySn,
            0.0f,
            aimHoriz[VX] * dySn + aimHoriz[VZ] * dyCs);
        const float dfLen = std::sqrt(
            dlgForward[VX] * dlgForward[VX] + dlgForward[VZ] * dlgForward[VZ]);
        if (dfLen > 1e-5f) {
            dlgForward[VX] /= dfLen;
            dlgForward[VZ] /= dfLen;
        } else {
            dlgForward = aimHoriz;
        }

        // Pitch in the same sign convention as normal FP camera so normals,
        // culling, and screen orientation stay completely normal.
        // Positive pitch angle points downward (-sin(pitch) in Y).
        const float aimPitchRad = -std::asin(
            aimDir[VY] < -0.95f ? -0.95f : (aimDir[VY] > 0.95f ? 0.95f : aimDir[VY]));
        const float dlgPitchRad = aimPitchRad +
            ((g_dialogPitchSmoothed + kDialogPitchDownOffsetDegrees) * kPiValue / 180.0f);
        const float dpCs = std::cos(dlgPitchRad);
        const float dpSn = std::sin(dlgPitchRad);

        const zVEC3 dlgAt(
            dlgForward[VX] * dpCs,
            -dpSn,
            dlgForward[VZ] * dpCs);
        const zVEC3 dlgUp(
            dlgForward[VX] * dpSn,
            dpCs,
            dlgForward[VZ] * dpSn);
        const zVEC3 dlgRight(
            dlgForward[VZ],
            0.0f,
            -dlgForward[VX]);
        const zVEC3 dlgEyePos =
            basePos + dlgForward * zVEC3(g_cameraForwardOffset);

        const float invBlend = 1.0f - dialogBlend;
        eyePos = fpEyePos * invBlend + dlgEyePos * dialogBlend;

        zVEC3 blendedAt = fpAt * invBlend + dlgAt * dialogBlend;
        const float atLen = std::sqrt(
            blendedAt[VX] * blendedAt[VX] +
            blendedAt[VY] * blendedAt[VY] +
            blendedAt[VZ] * blendedAt[VZ]);
        if (atLen > 1e-5f) {
            at = zVEC3(
                blendedAt[VX] / atLen,
                blendedAt[VY] / atLen,
                blendedAt[VZ] / atLen);
        }

        zVEC3 blendedUp = fpUp * invBlend + dlgUp * dialogBlend;
        const float upLen = std::sqrt(
            blendedUp[VX] * blendedUp[VX] +
            blendedUp[VY] * blendedUp[VY] +
            blendedUp[VZ] * blendedUp[VZ]);
        if (upLen > 1e-5f) {
            up = zVEC3(
                blendedUp[VX] / upLen,
                blendedUp[VY] / upLen,
                blendedUp[VZ] / upLen);
        }

        zVEC3 blendedHoriz(at[VX], 0.0f, at[VZ]);
        const float bhLen = std::sqrt(
            blendedHoriz[VX] * blendedHoriz[VX] + blendedHoriz[VZ] * blendedHoriz[VZ]);
        if (bhLen > 1e-5f) {
            blendedHoriz[VX] /= bhLen;
            blendedHoriz[VZ] /= bhLen;
            right = zVEC3(blendedHoriz[VZ], 0.0f, -blendedHoriz[VX]);
            forward = blendedHoriz;
        } else {
            right = fpRight * invBlend + dlgRight * dialogBlend;
            forward = dlgForward;
        }
    }

    if (!FpFinite(eyePos) || !FpFinite(at) || !FpFinite(up)) return;
    cameraWorld.SetRightVector(right);
    cameraWorld.SetUpVector(up);
    cameraWorld.SetAtVector(at);
    cameraWorld.SetTranslation(eyePos);
    g_fpPose.owner = npc;
    g_fpPose.host = camVob;
    g_fpPose.basis = cameraWorld;
    g_fpPose.sampledHead = headPos;
    const float activeForwardDistance =
        (dialogBlend > 0.0f) ? g_cameraForwardOffset : fpForwardDistance;
    g_fpPose.offset = zVEC3(0.0f, g_cameraHeightOffset, 0.0f) +
        forward * zVEC3(activeForwardDistance);
    if (g_monitorEnabled) ++g_fpStats.ai;
    camVob->SetTrafoObjToWorld(cameraWorld);
}

using DoAIHookFunction = void(__fastcall*)(zCAICamera*, void*, zCVob*, int&);
static void __fastcall Hooked_zCAICamera_DoAI(zCAICamera*, void*, zCVob*, int&);
static auto s_hookDoAI = Union::CreateHook(
    SIGNATURE_OF(&zCAICamera::DoAI), &Hooked_zCAICamera_DoAI, Union::HookType::Hook_Detours);
static void __fastcall Hooked_zCAICamera_DoAI(
    zCAICamera* camera, void* ignoredEdx, zCVob* hostVob, int& state)
{
    ((DoAIHookFunction)s_hookDoAI)(camera, ignoredEdx, hostVob, state);
    ApplyHeadCamera(camera, hostVob);
}

// ---------------------------------------------------------------------------
// Mode switch
// ---------------------------------------------------------------------------
static void SetNativeFirstPerson(bool enabled) {
    zCAICamera* camera =
        zCAICamera::current;
    if (!camera) return;

    zCAICamera::bCamChanges = 1;
    zSTRING mode(
        enabled ? "CAMMODFIRSTPERSON" : "CAMMODNORMAL");
    camera->SetMode(mode, camera->targetVobList);
    zCAICamera::bCamChanges = enabled ? 0 : 1;

    g_pitchDegrees = 0.0f;
    ResetViewState();
    g_fpPose = FpPose();
    g_yawValid = false;
    g_nativeFirstPersonActive = enabled;
    if (!enabled) {
        UpdateHeadVisibility(false, player);
        UpdateBodyAlpha(false, player);
        RestoreFov();
        RestoreNearClip();
    }
}
