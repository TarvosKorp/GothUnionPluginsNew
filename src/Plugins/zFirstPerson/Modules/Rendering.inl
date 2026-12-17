// Render-time BSP camera resample + soft-skin head-subtree culling (G2A)
// ---------------------------------------------------------------------------
struct FpPose {
    oCNpc* owner = nullptr;
    zCVob* host = nullptr;
    zMAT4 basis;
    zVEC3 offset, sampledHead;
};
static FpPose g_fpPose;
static bool g_fpLate = true;
static float g_fpHeadWeightThreshold = 0.5f;
static bool g_fpCullHeadSubtree = true;

struct FpStats {
    int frames = 0, bound = 0, bsp = 0, skins = 0, rejected = 0, allSkins = 0;
    int faces = 0, cut = 0, ai = 0;
    float ms = 0, head = 0, before = 0, view = 0, after = 0;
    unsigned long started = 0;
};
static FpStats g_fpStats;
static void FpPeak(float& peak, float sample) {
    if (sample > peak) peak = sample;
}
static bool FpFinite(const zVEC3& v) {
    return std::isfinite(v[VX]) && std::isfinite(v[VY]) && std::isfinite(v[VZ]);
}
static int FpNodeIndex(zCModel* model, zCModelNodeInst* node) {
    if (model && node) {
        for (int i = 0; i < model->nodeList.GetNum(); ++i)
            if (model->nodeList[i] == node) return i;
    }
    return -1;
}
static bool FpBound(zCCamera& cam, oCNpc* npc) {
    return npc && g_fpPose.owner == npc && player == npc && ogame &&
        ogame->camera == &cam && g_fpPose.host && cam.connectedVob == g_fpPose.host &&
        CanBindHeadCamera(zCAICamera::current, g_fpPose.host) &&
        g_head.model && npc->GetModel() == g_head.model &&
        FpNodeIndex(g_head.model, g_head.node) >= 0;
}

static void FpResample(zCCamera& cam, oCNpc* npc, bool atBsp) {
    const zVEC3 head = npc->GetTrafoModelNodeToWorld(g_head.node).GetTranslation();
    const zVEC3 eye = head + g_fpPose.offset;
    if (!FpFinite(eye)) return;
    zCVob* vob = g_fpPose.host;
    const float gap = eye.Distance(vob->trafoObjToWorld.GetTranslation());
    const float viewGap = atBsp ? (cam.trafoView * eye).Length() : 0.0f;
    if (g_monitorEnabled) {
        FpPeak(g_fpStats.head, head.Distance(g_fpPose.sampledHead));
        FpPeak(g_fpStats.before, gap);
        FpPeak(g_fpStats.view, viewGap);
    }
    if (!g_fpLate || cam.tremorToggle || vob->isInMovementMode != zCVob::zVOB_MOVE_MODE_NOTINBLOCK)
        return;
    zMAT4 desired = g_fpPose.basis;
    desired.SetTranslation(eye);
    if (gap > 0.02f) vob->SetTrafoObjToWorld(desired);
    if (atBsp && (gap > 0.02f || viewGap > 0.05f)) {
        cam.SetTransform(zCAM_TRAFO_VIEW, desired.InverseLinTrafo());
        cam.Activate();
        cam.SetUpFrustum();
    }
    if (g_monitorEnabled && atBsp)
        FpPeak(g_fpStats.after, (cam.trafoView * eye).Length());
}

using FpBspFn = void(__fastcall*)(zCBspTree*, void*);
static void __fastcall FpBspRender(zCBspTree* tree, void* edx);
static auto s_hookFpBspRender = Union::CreateHook(
    SIGNATURE_OF(&zCBspTree::Render), &FpBspRender, Union::HookType::Hook_Detours);
static void __fastcall FpBspRender(zCBspTree* tree, void* edx) {
    if (g_fpLate && g_nativeFirstPersonActive && ogame && ogame->camera &&
        zCCamera::activeCam == ogame->camera && player && player->GetHomeWorld() &&
        tree == &player->GetHomeWorld()->bspTree && FpBound(*ogame->camera, player)) {
        if (g_monitorEnabled) ++g_fpStats.bsp;
        FpResample(*ogame->camera, player, true);
    }
    ((FpBspFn)s_hookFpBspRender)(tree, edx);
}

using FpSkinFn = int(__fastcall*)(zCMeshSoftSkin*, zTRenderContext&,
    const zCArray<zMAT4*>&, zCRenderLightContainer*, float);
static int __fastcall FpDrawSkin(zCMeshSoftSkin*, zTRenderContext&,
    const zCArray<zMAT4*>&, zCRenderLightContainer*, float);
static auto s_hookFpSkinRender = Union::CreateHook(
    SIGNATURE_OF(&zCMeshSoftSkin::RenderSoftSkin), &FpDrawSkin, Union::HookType::Hook_Detours);
static_assert(sizeof(zCMeshSoftSkin::zTWeightEntry) == 17, "G2A packed weights");
static_assert(sizeof(zTPMTriangle) == 6 && sizeof(int) == 4, "G2A mesh layout");

struct FpVertex { float head; };
struct FpSwap {
    zCArrayAdapt<zTPMTriangle>* list;
    zTPMTriangle* saved;
    int count;
    size_t first;
};
struct FpScratch {
    std::vector<FpVertex> vertices;
    std::vector<zTPMTriangle> indices;
    std::vector<FpSwap> swaps;
};
static FpScratch g_fpScratch;
static bool g_fpBusy = false;

static bool FpSkinHeadWeights(zCMeshSoftSkin& skin, zCModel& model,
    const zCArray<zMAT4*>& bones, FpScratch& tmp)
{
    const int n = skin.posList.GetNum(), count = bones.GetNum();
    if (n <= 0 || n > 65536 || !skin.vertWeightStream || !bones.GetArray() || !g_head.node)
        return false;
    const int limit = count < 256 ? count : 256;
    bool headSubtreeBone[256] = {};
    for (int i = 0; i < limit && i < model.nodeList.GetNum(); ++i)
        headSubtreeBone[i] = IsHeadSubtreeNode(model.nodeList[i]);

    unsigned char* saved = skin.iterator;
    int bytes = skin.GetVertWeightStreamSize();
    skin.iterator = saved;
    if (bytes < 4 * n || bytes > 64 * 1024 * 1024) return false;
    const unsigned char* p = skin.vertWeightStream;
    tmp.vertices.resize(n);
    for (int v = 0; v < n; ++v) {
        if (bytes < 4) return false;
        int num;
        std::memcpy(&num, p, 4); p += 4; bytes -= 4;
        if (num < 1 || num > 256 || num > bytes / 17) return false;
        float head = 0.0f, total = 0.0f;
        for (int j = 0; j < num; ++j, p += 17, bytes -= 17) {
            float f[4];
            std::memcpy(f, p, sizeof(f));
            const int id = p[16];
            if (id >= limit || id >= model.nodeList.GetNum() || !bones[id] ||
                !(f[0] >= 0.0f && f[0] <= 1.001f)) return false;
            if (headSubtreeBone[id]) head += f[0];
            total += f[0];
        }
        if (!(total > 0.001f)) return false;
        tmp.vertices[v].head = head / total;
    }
    return true;
}

static bool FpBuildMask(zCMeshSoftSkin& skin, FpScratch& tmp) {
    tmp.swaps.clear();
    tmp.indices.clear();
    if (!skin.subMeshList || skin.numSubMeshes < 1 || skin.numSubMeshes > 1024)
        return false;
    int cut = 0;
    for (int s = 0; s < skin.numSubMeshes; ++s) {
        auto& sub = skin.subMeshList[s];
        const int nt = sub.triList.GetNum(), nw = sub.wedgeList.GetNum();
        if (nt == 0) continue;
        if (nt < 0 || nt > 1000000 || tmp.indices.size() + nt > 1000000u ||
            nw < 1 || !sub.triList.GetArray() || !sub.wedgeList.GetArray()) return false;
        const size_t start = tmp.indices.size();
        const int oldCut = cut;
        tmp.indices.resize(start + nt);
        for (int t = 0; t < nt; ++t) {
            zTPMTriangle& tri = tmp.indices[start + t];
            tri = sub.triList[t];
            const FpVertex* v[3];
            for (int j = 0; j < 3; ++j) {
                if (tri.wedge[j] >= nw) return false;
                const size_t pos = sub.wedgeList[tri.wedge[j]].position;
                if (pos >= tmp.vertices.size()) return false;
                v[j] = &tmp.vertices[pos];
            }
            const bool boundToHeadSubtree =
                v[0]->head >= g_fpHeadWeightThreshold &&
                v[1]->head >= g_fpHeadWeightThreshold &&
                v[2]->head >= g_fpHeadWeightThreshold;
            if (boundToHeadSubtree) {
                tri.wedge[2] = tri.wedge[1] = tri.wedge[0];
                ++cut;
            }
        }
        if (cut != oldCut)
            tmp.swaps.push_back({ &sub.triList, sub.triList.GetArray(), nt, start });
    }
    if (g_monitorEnabled) {
        g_fpStats.cut += cut;
        g_fpStats.faces += static_cast<int>(tmp.indices.size());
    }
    return true;
}

struct FpIndexScope {
    FpScratch& tmp;
    explicit FpIndexScope(FpScratch& storage) : tmp(storage) {
        for (const FpSwap& item : tmp.swaps)
            item.list->SetArray(tmp.indices.data() + item.first, item.count);
    }
    ~FpIndexScope() {
        for (const FpSwap& item : tmp.swaps)
            item.list->SetArray(item.saved, item.count);
    }
};
struct FpBusyScope {
    FpBusyScope() { g_fpBusy = true; }
    ~FpBusyScope() { g_fpBusy = false; }
};
static int __fastcall FpDrawSkin(zCMeshSoftSkin* skin, zTRenderContext& ctx,
    const zCArray<zMAT4*>& bones, zCRenderLightContainer* lights, float amount)
{
    const FpSkinFn draw = (FpSkinFn)s_hookFpSkinRender;
    if (g_monitorEnabled) ++g_fpStats.allSkins;
    if (!g_fpCullHeadSubtree || g_fpBusy || !skin || !player || ctx.vob != player ||
        !ctx.cam || !g_nativeFirstPersonActive || !FpBound(*ctx.cam, player) ||
        (ctx.world && ctx.world != player->GetHomeWorld()))
        return draw(skin, ctx, bones, lights, amount);
    if (g_monitorEnabled) ++g_fpStats.skins;
    FpBusyScope busy;
    FpScratch& tmp = g_fpScratch;
    bool ok = false;
    try {
        ok = FpSkinHeadWeights(*skin, *g_head.model, bones, tmp) && FpBuildMask(*skin, tmp);
    } catch (...) { ok = false; }
    if (!ok) {
        if (g_monitorEnabled) ++g_fpStats.rejected;
        return draw(skin, ctx, bones, lights, amount);
    }
    FpIndexScope mask(tmp);
    return draw(skin, ctx, bones, lights, amount);
}

static void FpReport() {
    FpStats& st = g_fpStats;
    if (!g_monitorEnabled) { st = FpStats(); return; }
    const unsigned long now = ::GetTickCount();
    if (!st.started) st.started = now;
    if (now - st.started < 500) return;
    char line[384];
    std::snprintf(line, sizeof(line),
        "[FP] msMax=%.1f ai=%d frames=%d bound=%d bsp=%d headDeltaMax=%.2f "
        "vobErrMax=%.2f viewErrMax=%.2f postErrMax=%.2f "
        "allSkins=%d skins=%d rejected=%d cut=%d/%d\n",
        st.ms, st.ai, st.frames, st.bound, st.bsp, st.head, st.before,
        st.view, st.after, st.allSkins, st.skins, st.rejected, st.cut, st.faces);
    WriteMonitorLine(line);
    st = FpStats(); st.started = now;
}

using WorldRenderFunction = void(__fastcall*)(zCWorld*, void*, zCCamera&);
static void __fastcall Hooked_zCWorld_Render(zCWorld* self, void* ignoredEdx, zCCamera& camera);
static auto s_hookWorldRender = Union::CreateHook(
    SIGNATURE_OF(&zCWorld::Render), &Hooked_zCWorld_Render, Union::HookType::Hook_Detours);
static void __fastcall Hooked_zCWorld_Render(
    zCWorld* self, void* ignoredEdx, zCCamera& camera)
{
    WorldRenderFunction original = (WorldRenderFunction)s_hookWorldRender;

    oCNpc* npc = player;
    if (!g_nativeFirstPersonActive || !npc || !ogame || &camera != ogame->camera ||
        self != npc->GetHomeWorld()) {
        original(self, ignoredEdx, camera);
        return;
    }
    if (g_monitorEnabled) {
        ++g_fpStats.frames;
        if (ztimer) FpPeak(g_fpStats.ms, ztimer->frameTimeFloat);
    }
    if (FpBound(camera, npc)) {
        if (g_monitorEnabled) ++g_fpStats.bound;
        FpResample(camera, npc, false);
    }
    if (!CanBindHeadCamera(zCAICamera::current, camera.connectedVob)) {
        original(self, ignoredEdx, camera);
        return;
    }

    const int showVisual = npc->showVisual ? 1 : 0;
    const int alphaEnabled = npc->visualAlphaEnabled ? 1 : 0;
    const float alpha = npc->visualAlpha;
    zCModel* model = npc->GetModel();
    const int modelVisible = (model && model->isVisible) ? 1 : 0;
    const int handsOnly = (model && model->m_bDrawHandVisualsOnly) ? 1 : 0;

    ForceBodyVisible(npc);
    original(self, ignoredEdx, camera);
    if (player != npc) return;
    npc->showVisual = showVisual;
    npc->visualAlphaEnabled = alphaEnabled ? 1 : 0;
    npc->visualAlpha = alpha;
    if (model && model == npc->GetModel()) {
        model->isVisible = modelVisible;
        model->m_bDrawHandVisualsOnly = handsOnly;
    }
}
