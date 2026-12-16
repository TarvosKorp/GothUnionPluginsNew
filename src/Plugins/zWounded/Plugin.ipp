// zWounded — automatic wounded animation overlay for humanoid NPCs.
// Shared implementation for Gothic I Classic and Gothic II: Night of the Raven.

#include <Windows.h>
#include <unordered_map>
#include <unordered_set>

namespace GOTHIC_NAMESPACE {

static const zSTRING WOUNDED_MDS("HUMANS_WOUNDED.MDS");
static std::unordered_map<oCNpc*, int> g_woundedNpcs;
static DWORD g_lastWoundedScan = 0;

static void UpdateWoundedOverlays(oCGame* game) {
    const DWORD now = GetTickCount();
    if (now - g_lastWoundedScan < 500)
        return;

    g_lastWoundedScan = now;

    if (!game || game->inLoadSaveGame || !player || !player->GetModel())
        return;

    oCWorld* world = game->GetGameWorld();
    if (!world)
        return;

    const bool enabled = !zoptions || zoptions->ReadInt("zWounded", "Enabled", 1) != 0;

    zCArray<zCVob*> npcVobs;
    world->SearchVobListByBaseClass(player->_GetClassDef(), npcVobs, nullptr);

    std::unordered_set<oCNpc*> present;
    zCVob** vobs = npcVobs.GetArray();

    for (int i = 0; i < npcVobs.GetNumInList(); ++i) {
        oCNpc* npc = static_cast<oCNpc*>(vobs[i]);
        if (!npc)
            continue;

        zCModel* model = npc->GetModel();
        if (!model || model->modelProtoList.GetNum() <= 0)
            continue;

        zCModelPrototype* proto = model->modelProtoList[0];
        if (!proto || proto->modelProtoName != "HUMANS")
            continue;

        present.insert(npc);

        auto state = g_woundedNpcs.find(npc);
        bool overlayApplied = state != g_woundedNpcs.end() && state->second == npc->instanz;

        // A reused NPC address must not inherit the previous occupant's state.
        if (state != g_woundedNpcs.end() && !overlayApplied) {
            g_woundedNpcs.erase(state);
            state = g_woundedNpcs.end();
        }

        const int hpMax = npc->GetAttribute(1);
        const int hp = npc->GetAttribute(0);
        const bool wounded = enabled && hp > 0 && hpMax > 0 && hp * 100 < hpMax * 10;

        if (wounded && !overlayApplied) {
            npc->ApplyOverlay(WOUNDED_MDS);
            g_woundedNpcs[npc] = npc->instanz;
        }
        else if (!wounded && overlayApplied) {
            npc->RemoveOverlay(WOUNDED_MDS);
            g_woundedNpcs.erase(npc);
        }
    }

    // Forget NPCs that have left the current world.
    for (auto it = g_woundedNpcs.begin(); it != g_woundedNpcs.end();) {
        if (present.find(it->first) == present.end())
            it = g_woundedNpcs.erase(it);
        else
            ++it;
    }
}

using OGameRenderFn = void(__fastcall*)(oCGame*, void*);
static void __fastcall Hook_oCGame_Render(oCGame* self, void* vtable);

static auto s_hookOGameRender =
    Union::CreateHook(SIGNATURE_OF(&oCGame::Render), &Hook_oCGame_Render, Union::HookType::Hook_Detours);

static void __fastcall Hook_oCGame_Render(oCGame* self, void* vtable) {
    ((OGameRenderFn)s_hookOGameRender)(self, vtable);
    UpdateWoundedOverlays(self);
}

} // namespace GOTHIC_NAMESPACE