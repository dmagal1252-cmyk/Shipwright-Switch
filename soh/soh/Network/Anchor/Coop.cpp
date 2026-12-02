#include "Coop.h"
#include "Anchor.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cfloat>
#include <cmath>
#include <cstdlib>
#include <chrono>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <map>
#include <mutex>
#include <set>

#include <SDL2/SDL.h>
#include <ship/Context.h>

#include "soh/ActorDB.h"
#include "soh/ShipUtils.h"
#include "soh/frame_interpolation.h"
#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/Enhancements/game-interactor/GameInteractor_Hooks.h"
#include "soh/Notification/Notification.h"
#include "soh/ObjectExtension/ActorListIndex.h"
#include "soh/util.h"
#include "soh/SaveManager.h"

extern "C" {
#include "macros.h"
#include "variables.h"
#include "functions.h"
#include "soh/cvar_prefixes.h"
#include "textures/parameter_static/parameter_static.h"
#include "src/overlays/actors/ovl_En_Bom/z_en_bom.h"
#include "src/overlays/actors/ovl_En_Kanban/z_en_kanban.h"
#include "BossActionIncludes.inc"
void Player_DetachHeldActor(PlayState* play, Player* player);
#include "src/overlays/actors/ovl_Obj_Oshihiki/z_obj_oshihiki.h"
#include "src/overlays/actors/ovl_Obj_Syokudai/z_obj_syokudai.h"
#include "src/overlays/actors/ovl_Bg_Ydan_Sp/z_bg_ydan_sp.h"
#include "src/overlays/actors/ovl_Obj_Lift/z_obj_lift.h"
// The web's own phases (defined, not static, in z_bg_ydan_sp.c): replayed here for the partner's web
void BgYdanSp_FloorWebIdle(BgYdanSp* web, PlayState* play);
void BgYdanSp_FloorWebBreaking(BgYdanSp* web, PlayState* play);
void BgYdanSp_BurnFloorWeb(BgYdanSp* web, PlayState* play);
void BgYdanSp_BurnWallWeb(BgYdanSp* web, PlayState* play);
void BgYdanSp_WallWebIdle(BgYdanSp* web, PlayState* play);
void BgYdanSp_BurnWeb(BgYdanSp* web, PlayState* play);
void ObjLift_SetupShake(ObjLift* lift);
void ObjLift_SetupFall(ObjLift* lift);
void ObjLift_Wait(ObjLift* lift, PlayState* play);
void ObjLift_Shake(ObjLift* lift, PlayState* play);
void ObjLift_Fall(ObjLift* lift, PlayState* play);
// z_boss_goma.c: puts our copy in the owner's phase (timer / animFrameX100: the owner's, or -1), and reads ours for sending
int BossGoma_CoopForcePhase(BossGoma* boss, PlayState* play, int action, int timer, int animFrameX100);
void BossGoma_CoopPhaseExtra(BossGoma* boss, int* timer, int* animFrameX100);
extern PlayState* gPlayState;
extern Actor* gCoopUpdatingActor; // defined in z_actor.c: the actor whose own update is running
}

// Boss action table, generated from the boss sources by tools/gen_boss_table.py
#include "BossActions.inc"

// The drawing code lives OUTSIDE every namespace on purpose: OPEN_DISPS / CLOSE_DISPS declare
// FrameInterpolation_RecordOpenChild / RecordCloseChild at block scope, and inside a namespace that would declare
// *another* function (C++ linkage) instead of the game's C one -> link error.
static void CoopHearts_Setup();
static void CoopHearts_DrawRow(const AnchorClient& client, float baseY, Vtx* quad);

namespace Coop {

using namespace CoopCore;

namespace {

constexpr int kFakeSlots = 24;        // injected hits per frame (extra ones wait for the next frame)
constexpr int kMaxSentPerFrame = 24;  // outgoing damage packets per frame

std::recursive_mutex sMutex;
int64_t NowMs(); // (defined further down)
std::atomic<int> sGuestFile{ -1 };   // save slot whose file is protected (guest session), -1 = none
std::atomic<bool> sCommitWrite{ false }; // the next write of that file is allowed (the player asked to keep the world)
std::atomic<bool> sSkippedNotice{ false };
std::atomic<int> sSkippedSaves{ 0 };
std::atomic<int> sGuestDropped{ 0 };
std::map<Actor*, int64_t> sRemoteRuntime; // enemies created while playing that the PARTNER hit / killed here (exact copy)
DeadKeySet sAnnounced;  // defeats already communicated (sent or received) for the current incarnation of the enemy
DeadKeySet sRemoteDead; // defeats the partner reported for enemies that are not loaded here (yet)
std::vector<HitEvent> sHits;
std::vector<KillEvent> sKills;
std::vector<Actor*> sLethalTargets; // enemies hit with a forced-lethal hit this frame (only valid within one frame)
Stats sStats;
EventLog sLog;

// Shared bottles / healing (see the "Bottles" and "Shared health" sections below)
HealthWatcher sHealth;
BottleGrantWindow sBottleGrants;
uint8_t sBottleSnap[kBottleSlots] = { 0xFF, 0xFF, 0xFF, 0xFF }; // contents of the four bottles one frame ago
bool sBottleSnapValid = false;
bool sDeathAnnounced = false;     // this death was already announced to the team (once per death)
bool sPendingTeamDeath = false;   // the team failed while our Link could not die yet (cutscene, item, talking...)
int64_t sPendingTeamDeathFrame = 0;
// Quest flags safety net (see CoopCore.hpp): what each flag array looked like at the last check
constexpr int kEventWords = 14, kItemGetWords = 4, kInfWords = 29; // infTable's last row (swordless flag) is not shared
uint16_t sSnapEvent[kEventWords];
uint16_t sSnapItemGet[kItemGetWords];
uint16_t sSnapInf[kInfWords];
bool sFlagSnapValid = false;
std::map<int, int64_t> sLastBackupMs; // when each save file was last backed up (kept across reconnections)
bool sBackupOnConnect = false;

// Stand-in for the remote player's weapon. Remote hits are injected as if this collider had touched the enemy.
ColliderInfo sFakeAtInfo[kFakeSlots];
Collider sFakeAtCollider;
int sFakeSlot = 0;
int sSentThisFrame = 0;

// MARK: - Logging (menu list + spdlog + coop-log.txt next to the config, so a test can be diagnosed afterwards)

void AppendToFile(const char* line) {
    static std::ofstream file;
    static bool tried = false;
    static size_t written = 0;

    if (!tried) {
        tried = true;
        try {
            auto path = Ship::Context::GetPathRelativeToAppDirectory("coop-log.txt");
            file.open(path, std::ios::out | std::ios::app);
            if (file.is_open()) {
                file << "=== co-op session start (protocol " << Anchor::clientVersion << ") ===\n";
            }
        } catch (...) {
        }
    }

    if (!file.is_open() || written > (1u << 20)) {
        return;
    }

    file << line << "\n";
    file.flush();
    written += std::strlen(line) + 1;
}

void CoopLog(const char* fmt, ...) {
    char message[240];
    va_list args;
    va_start(args, fmt);
    std::vsnprintf(message, sizeof(message), fmt, args);
    va_end(args);

    unsigned frame = gPlayState != nullptr ? static_cast<unsigned>(gPlayState->gameplayFrames) : 0u;
    char line[280];
    std::snprintf(line, sizeof(line), "f%u %s", frame, message);

    sLog.Add(line);
    SPDLOG_INFO("[Coop] {}", line);
    AppendToFile(line);
}

// MARK: - Helpers

// "scene=.. room=.. actor=0x.. idx=.. (En_Dekubaba)": the actor's name makes the logs readable
std::string KeyLabel(const ActorKey& key) {
    std::string name = "?";
    try {
        if (ActorDB::Instance != nullptr && key.actorId >= 0 && key.actorId < ActorDB::Instance->GetEntryCount()) {
            name = ActorDB::Instance->RetrieveEntry(key.actorId).name;
        }
    } catch (...) {
    }
    return key.ToString() + " (" + name + ")";
}

bool SyncEnabled() {
    Anchor* anchor = Anchor::Instance;
    return anchor != nullptr && anchor->isConnected && ShareEnabled() && gPlayState != nullptr &&
           anchor->IsSaveLoaded();
}

bool IsCombatant(const Actor* actor) {
    return actor != nullptr && (actor->category == ACTORCAT_ENEMY || actor->category == ACTORCAT_BOSS);
}

ActorKey MakeKey(const Actor* actor) {
    ActorKey key;
    if (actor == nullptr || gPlayState == nullptr) {
        return key;
    }
    key.scene = gPlayState->sceneNum;
    key.room = actor->room;
    key.actorId = actor->id;
    key.index = GetActorListIndex(actor);
    return key;
}

// Finds the live local copy of an enemy / boss.
Actor* FindActor(const ActorKey& key) {
    if (gPlayState == nullptr || gPlayState->sceneNum != key.scene) {
        return nullptr;
    }

    const int categories[2] = { ACTORCAT_ENEMY, ACTORCAT_BOSS };
    for (int category : categories) {
        for (Actor* actor = gPlayState->actorCtx.actorLists[category].head; actor != nullptr; actor = actor->next) {
            if (actor->update == nullptr) {
                continue; // already killed
            }
            if (actor->id != key.actorId || actor->room != key.room) {
                continue;
            }
            if (GetActorListIndex(actor) != key.index) {
                continue;
            }
            return actor;
        }
    }
    return nullptr;
}

void MarkRemoteRuntime(Actor* actor) {
    const int64_t now = NowMs();
    for (auto it = sRemoteRuntime.begin(); it != sRemoteRuntime.end();) {
        it = (now - it->second > 6000) ? sRemoteRuntime.erase(it) : std::next(it);
    }
    sRemoteRuntime[actor] = now;
}

// The local copy of an enemy that has no index (created while playing): the nearest of that kind near where the partner
// saw it. Other enemies are found by their key.
Actor* FindActorFor(const ActorKey& key, bool byPos, int32_t px, int32_t py, int32_t pz) {
    if (!byPos) {
        return FindActor(key);
    }
    if (gPlayState == nullptr || gPlayState->sceneNum != key.scene) {
        return nullptr;
    }
    std::vector<std::array<int32_t, 3>> points;
    std::vector<Actor*> actors;
    for (Actor* actor = gPlayState->actorCtx.actorLists[ACTORCAT_ENEMY].head; actor != nullptr; actor = actor->next) {
        if (actor->update == nullptr || actor->id != key.actorId || GetActorListIndex(actor) >= 0) {
            continue;
        }
        points.push_back({ static_cast<int32_t>(actor->world.pos.x), static_cast<int32_t>(actor->world.pos.y),
                           static_cast<int32_t>(actor->world.pos.z) });
        actors.push_back(actor);
    }
    const int nearest = NearestWithin(points, px, py, pz, kRuntimeEnemyRadius);
    return nearest < 0 ? nullptr : actors[nearest];
}

bool IsInjectedInfo(const ColliderInfo* info) {
    return info >= &sFakeAtInfo[0] && info < &sFakeAtInfo[kFakeSlots];
}

int ElementIndexOf(Collider* collider, ColliderInfo* info) {
    if (collider->shape == COLSHAPE_JNTSPH) {
        ColliderJntSph* jntSph = (ColliderJntSph*)collider;
        for (int i = 0; jntSph->elements != nullptr && i < jntSph->count; i++) {
            if (&jntSph->elements[i].info == info) {
                return i;
            }
        }
    } else if (collider->shape == COLSHAPE_TRIS) {
        ColliderTris* tris = (ColliderTris*)collider;
        for (int i = 0; tris->elements != nullptr && i < tris->count; i++) {
            if (&tris->elements[i].info == info) {
                return i;
            }
        }
    }
    return 0;
}

// Returns the element to hit: the requested one if it can be hit, else the first element that can.
ColliderInfo* SelectElement(Collider* collider, int elem) {
    switch (collider->shape) {
        case COLSHAPE_JNTSPH: {
            ColliderJntSph* jntSph = (ColliderJntSph*)collider;
            if (jntSph->elements == nullptr || jntSph->count <= 0) {
                return nullptr;
            }
            int wanted = (elem >= 0 && elem < jntSph->count) ? elem : 0;
            if (jntSph->elements[wanted].info.bumperFlags & BUMP_ON) {
                return &jntSph->elements[wanted].info;
            }
            for (int i = 0; i < jntSph->count; i++) {
                if (jntSph->elements[i].info.bumperFlags & BUMP_ON) {
                    return &jntSph->elements[i].info;
                }
            }
            return nullptr;
        }
        case COLSHAPE_CYLINDER: {
            ColliderCylinder* cylinder = (ColliderCylinder*)collider;
            return (cylinder->info.bumperFlags & BUMP_ON) ? &cylinder->info : nullptr;
        }
        case COLSHAPE_TRIS: {
            ColliderTris* tris = (ColliderTris*)collider;
            if (tris->elements == nullptr || tris->count <= 0) {
                return nullptr;
            }
            int wanted = (elem >= 0 && elem < tris->count) ? elem : 0;
            if (tris->elements[wanted].info.bumperFlags & BUMP_ON) {
                return &tris->elements[wanted].info;
            }
            for (int i = 0; i < tris->count; i++) {
                if (tris->elements[i].info.bumperFlags & BUMP_ON) {
                    return &tris->elements[i].info;
                }
            }
            return nullptr;
        }
        case COLSHAPE_QUAD: {
            ColliderQuad* quad = (ColliderQuad*)collider;
            return (quad->info.bumperFlags & BUMP_ON) ? &quad->info : nullptr;
        }
        default:
            return nullptr;
    }
}

// The ordinal-th AC collider registered this frame by `target` (registration order matches on every device).
Collider* FindAcCollider(Actor* target, int ordinal) {
    CollisionCheckContext* ctx = &gPlayState->colChkCtx;
    Collider* first = nullptr;
    int seen = 0;

    for (int i = 0; i < ctx->colACCount; i++) {
        Collider* collider = ctx->colAC[i];
        if (collider == nullptr || collider->actor != target || !(collider->acFlags & AC_ON)) {
            continue;
        }
        if (first == nullptr) {
            first = collider;
        }
        if (seen == ordinal) {
            return collider;
        }
        seen++;
    }
    return first;
}

// Makes the enemy's collider look like it was just touched by an attack with the given damage type, exactly like
// CollisionCheck_SetATvsAC would have. CollisionCheck_Damage (which runs right after stage 0) then turns that into
// damage using the enemy's own damage table, and the enemy reacts through its normal code (recoil, effects, death).
HitResult InjectHit(Actor* target, const HitEvent& hit, bool lethal) {
    uint32_t dmgFlags = lethal ? static_cast<uint32_t>(DMG_SLASH_MASTER) : hit.dmgFlags;
    if (dmgFlags == 0) {
        return HitResult::Applied; // malformed (the damage table lookup would read out of bounds): drop it
    }
    if (sFakeSlot >= kFakeSlots) {
        return HitResult::Retry;
    }

    Collider* collider = FindAcCollider(target, hit.col);
    if (collider == nullptr) {
        return HitResult::Retry; // collider not registered this frame (enemy invulnerable / not updating)
    }

    ColliderInfo* info = SelectElement(collider, hit.elem);
    if (info == nullptr || (info->bumperFlags & BUMP_HIT)) {
        return HitResult::Retry; // nothing to hit, or this element was already hit this frame
    }

    Player* localPlayer = GET_PLAYER(gPlayState);
    Actor* attacker = localPlayer != nullptr ? &localPlayer->actor : nullptr;

    ColliderInfo* atInfo = &sFakeAtInfo[sFakeSlot++];
    std::memset(atInfo, 0, sizeof(*atInfo));
    atInfo->toucher.dmgFlags = dmgFlags;
    atInfo->toucher.effect = hit.effect;
    atInfo->toucher.damage = lethal ? std::max<uint8_t>(hit.damage, 8) : hit.damage;
    atInfo->toucherFlags = TOUCH_ON | TOUCH_HIT;

    sFakeAtCollider.actor = attacker;
    sFakeAtCollider.atFlags = AT_ON | AT_HIT | AT_TYPE_PLAYER;
    sFakeAtCollider.colType = COLTYPE_NONE;
    sFakeAtCollider.shape = COLSHAPE_QUAD;

    collider->acFlags |= AC_HIT;
    collider->ac = attacker;
    info->acHit = &sFakeAtCollider;
    info->acHitInfo = atInfo;
    info->bumperFlags |= BUMP_HIT;
    info->bumper.hitPos.x = static_cast<s16>(target->world.pos.x);
    info->bumper.hitPos.y = static_cast<s16>(target->world.pos.y);
    info->bumper.hitPos.z = static_cast<s16>(target->world.pos.z);
    target->colChkInfo.acHitEffect = atInfo->toucher.effect;

    if (lethal) {
        sLethalTargets.push_back(target);
    }
    return HitResult::Applied;
}

// MARK: - Stage 3: one simulation per enemy. The owner (lowest client id in the room) sends where its enemies are,
// the other devices keep running their own copy (animation, sounds, effects) but follow the owner's position.

std::map<ActorKey, PuppetState> sPuppets; // latest news per enemy, kept by the devices that do not own the room
int sStateTick = 0;
bool sPuppetRoom = false; // this frame: somebody else owns the enemies of the room we are in
uint32_t sOwnerId = 0;
bool sWasOwner = false;
std::map<uint32_t, int> sLastClientScene;      // scene each partner was in at the last check (boss fight alert)
std::map<uint32_t, int64_t> sLastStateFrame; // frame when each other player last sent us enemy states for this room
int sOwnerRoomKey = -1;                       // scene * 256 + room that the ownership below refers to
int64_t sListenUntilFrame = 0;                // after entering a room with others: listen before claiming it
bool sWasAloneHere = false;                   // we have been alone in this room: when somebody joins, we are the owner

bool PositionsSyncedFor(const Actor* actor) {
    if (actor->category == ACTORCAT_ENEMY) {
        return true;
    }
    return actor->category == ACTORCAT_BOSS && SyncBossPositionsEnabled();
}

// A packet whose sender lives in this device's "time" (same Link age). Unknown sender = not the same.
bool FromSameInstance(const nlohmann::json& payload) {
    if (!payload.contains("clientId") || !payload.at("clientId").is_number_unsigned()) {
        return false;
    }
    auto it = Anchor::Instance->clients.find(payload.at("clientId").get<uint32_t>());
    return it != Anchor::Instance->clients.end() && SameInstance(it->second.linkAge);
}

// Ids of the other players that are in the same scene and room as this device (and in the same time, see SameInstance)
void RoomMembers(std::vector<uint32_t>& others) {
    others.clear();
    for (auto& [id, client] : Anchor::Instance->clients) {
        if (client.self || !client.online || !client.isSaveLoaded || !SameInstance(client.linkAge)) {
            continue;
        }
        if (client.sceneNum != gPlayState->sceneNum || client.curRoomNum != gPlayState->roomCtx.curRoom.num) {
            continue;
        }
        others.push_back(client.clientId != 0 ? client.clientId : id);
    }
}

void UpdateOwnership() {
    std::vector<uint32_t> others;
    RoomMembers(others);
    uint32_t self = Anchor::Instance->ownClientId;

    if (!SyncPositionsEnabled() || others.empty() || self == 0) {
        sPuppetRoom = false;
        sOwnerId = self;
        if (sWasOwner) {
            CoopLog("no longer sharing enemy positions (alone in the room or option off)");
        }
        sWasOwner = false;
        if (gPlayState != nullptr && others.empty()) {
            // Alone here: whoever joins later joins OUR room (our enemies and fight stay as they are)
            sOwnerRoomKey = gPlayState->sceneNum * 256 + gPlayState->roomCtx.curRoom.num;
            sWasAloneHere = true;
        }
        return;
    }

    // Sticky owner: whoever already simulates the room keeps it (a player who joins a fight in progress follows it, even
    // with a lower id). A player that just entered listens for a moment before claiming anything.
    const int64_t frame = static_cast<int64_t>(gPlayState->gameplayFrames);
    const int roomKey = gPlayState->sceneNum * 256 + gPlayState->roomCtx.curRoom.num;
    if (roomKey != sOwnerRoomKey) {
        sOwnerRoomKey = roomKey;
        sListenUntilFrame = frame + kOwnerListenFrames;
        sLastStateFrame.clear();
        sWasOwner = false; // a new room: nothing is decided yet
        sWasAloneHere = false;
    }
    std::vector<uint32_t> fresh;
    for (const auto& [id, lastFrame] : sLastStateFrame) {
        if (frame - lastFrame <= kOwnerFreshFrames) {
            fresh.push_back(id);
        }
    }
    // having been alone in this very room counts as already owning it: the newcomer is the one who listens
    const bool selfWasOwner = sWasOwner || sWasAloneHere;
    sWasAloneHere = false;
    uint32_t chosen = ChooseOwner(self, selfWasOwner, others, fresh, frame < sListenUntilFrame);
    if (chosen == 0) {
        // still listening: behave on our own, claim nothing
        sPuppetRoom = false;
        sOwnerId = 0;
        sWasOwner = false;
        return;
    }
    sOwnerId = chosen;
    sPuppetRoom = sOwnerId != self;
    bool owner = !sPuppetRoom;
    if (owner && !sWasOwner) {
        sStats.ownerRooms++;
        CoopLog("this device now simulates the enemies of scene=%d room=%d (%d other player(s) there)",
                gPlayState->sceneNum, gPlayState->roomCtx.curRoom.num, static_cast<int>(others.size()));
    } else if (!owner && sWasOwner) {
        CoopLog("device #%u now simulates the enemies of this room, following it", static_cast<unsigned>(sOwnerId));
    }
    sWasOwner = owner;
}

// The owner tells the others where its enemies and bosses are (10 times per second, one packet for all of them)
void SendStates() {
    if (!sWasOwner || (++sStateTick % kStateSendIntervalFrames) != 0) {
        return;
    }

    std::vector<StateEntry> entries;
    const int categories[2] = { ACTORCAT_ENEMY, ACTORCAT_BOSS };
    for (int category : categories) {
        for (Actor* actor = gPlayState->actorCtx.actorLists[category].head; actor != nullptr; actor = actor->next) {
            if (entries.size() >= kMaxStateEntries) {
                break;
            }
            if (actor->update == nullptr || actor->room != gPlayState->roomCtx.curRoom.num ||
                !PositionsSyncedFor(actor)) {
                continue;
            }
            // only the ones that are actually being updated (not culled): the others did not move
            if (!(actor->flags & (ACTOR_FLAG_UPDATE_CULLING_DISABLED | ACTOR_FLAG_INSIDE_CULLING_VOLUME))) {
                continue;
            }
            ActorKey key = MakeKey(actor);
            if (!key.IsValid()) {
                continue;
            }
            StateEntry entry;
            entry.actorId = key.actorId;
            entry.index = key.index;
            entry.x = actor->world.pos.x;
            entry.y = actor->world.pos.y;
            entry.z = actor->world.pos.z;
            entry.rotY = actor->world.rot.y;
            entry.shapeRotY = actor->shape.rot.y;
            entry.health = actor->colChkInfo.health;
            entries.push_back(entry);
        }
    }

    if (entries.empty()) {
        return;
    }
    Anchor::Instance->SendPacket_ActorState(gPlayState->sceneNum, gPlayState->roomCtx.curRoom.num, entries);
    sStats.statesSent++;
}

} // namespace

// MARK: - Public API

bool ShareEnabled() {
    return CVarGetInteger(CVAR_REMOTE_ANCHOR("Coop.ShareCombat"), 1) != 0;
}

bool SyncPositionsEnabled() {
    return CVarGetInteger(CVAR_REMOTE_ANCHOR("Coop.SyncEnemyPositions"), 1) != 0;
}

bool SyncBossPositionsEnabled() {
    return CVarGetInteger(CVAR_REMOTE_ANCHOR("Coop.SyncBossPositions"), 1) != 0;
}

// Position sync only makes sense if both copies of an enemy think about the same two Links
bool TargetingEnabled() {
    return CVarGetInteger(CVAR_REMOTE_ANCHOR("Coop.EnemiesTargetBoth"), 0) != 0 || SyncPositionsEnabled();
}

void ApplyFirstRunDefaults() {
    // Loading a save file ends a guest session (the player's own file is what gets loaded)
    GameInteractor::Instance->RegisterGameHook<GameInteractor::OnLoadGame>([](int32_t) { EndGuestSession(); });

    static const char* const kDefaultsOn[] = { CVAR_ENHANCEMENT("DpadEquips"),
                                               CVAR_ENHANCEMENT("AssignableTunicsAndBoots") };
    bool changed = false;
    for (const char* name : kDefaultsOn) {
        // -1 = never set in the config. Anything else (including 0 chosen by the player) is left alone.
        if (CVarGetInteger(name, -1) == -1) {
            CVarSetInteger(name, 1);
            changed = true;
        }
    }
    if (changed) {
        CVarSave();
    }
}

// Players of different Link ages live in different "instances" of the world (another version of each scene, other enemies
// and NPCs, the time has moved on for one of them): they do not see each other and do not share combat or enemy positions.
// Items, flags, bottles and the team's death rule still apply to everybody.
bool SameInstance(int32_t otherLinkAge) {
    return otherLinkAge == gSaveContext.linkAge;
}

namespace {
void ResetWorldState(); // scenery and bombs, further down
bool WorldSyncActive();
}

void Reset() {
    std::lock_guard<std::recursive_mutex> lock(sMutex);
    sPuppets.clear();
    sPuppetRoom = false;
    sWasOwner = false;
    sWasAloneHere = false;
    sPendingTeamDeath = false;
    sDeathAnnounced = false;
    sOwnerRoomKey = -1;
    sLastStateFrame.clear();
    sLastClientScene.clear();
    sAnnounced.Clear();
    sRemoteDead.Clear();
    sRemoteRuntime.clear();
    sHits.clear();
    sKills.clear();
    sLethalTargets.clear();
    sHealth.Reset();
    sBottleGrants.Reset();
    sBottleSnapValid = false;
    sFlagSnapValid = false;
    ResetWorldState();
}

const Stats& GetStats() {
    return sStats;
}

std::vector<std::string> GetLogLines() {
    return sLog.Snapshot();
}

// MARK: - Sending (local events -> partner)

// Called from CollisionCheck_ApplyDamage for every AC element that was charged damage.
void OnLocalDamage(void* colliderPtr, void* infoPtr, float damage) {
    if (!SyncEnabled()) {
        return;
    }

    Collider* collider = static_cast<Collider*>(colliderPtr);
    ColliderInfo* info = static_cast<ColliderInfo*>(infoPtr);
    if (collider == nullptr || info == nullptr || !IsCombatant(collider->actor)) {
        return;
    }

    ColliderInfo* atInfo = info->acHitInfo;
    Collider* atCollider = info->acHit;
    if (atInfo == nullptr || atCollider == nullptr) {
        return;
    }

    // Hits that we injected ourselves (coming from the partner) must not be sent back
    if (IsInjectedInfo(atInfo)) {
        return;
    }

    // Only attacks that exist once in the whole co-op session are shared: the local player's own attacks (sword,
    // arrows, bombs, magic, ...), which are the ones with the player alignment. Anything an enemy does (or any
    // scenery) is simulated on both devices already, so sharing it would double the damage.
    if (!(atCollider->atFlags & AT_TYPE_PLAYER) || IsCombatant(atCollider->actor)) {
        return;
    }

    // A bomb / bombchu runs on every device (ours is announced to the partners, who spawn their own): each explosion
    // hits the enemies it reaches on its own screen, so relaying that damage would count it twice.
    if (atCollider->actor != nullptr && (atCollider->actor->id == ACTOR_EN_BOM || atCollider->actor->id == ACTOR_EN_BOM_CHU) &&
        WorldSyncActive()) {
        return;
    }

    if (atInfo->toucher.dmgFlags == 0) {
        return;
    }

    Actor* target = collider->actor;
    if (damage <= 0.0f && target->colChkInfo.damageEffect == 0) {
        return; // the hit did nothing (e.g. the enemy is immune to this attack)
    }

    ActorKey key = MakeKey(target);
    bool byPos = false;
    if (!key.IsValid()) {
        // An enemy created while playing (no index): the partner finds it by its kind and where it is
        if (key.scene < 0 || key.actorId < 0 || key.index >= 0 || target->category != ACTORCAT_ENEMY) {
            return;
        }
        if (key.room < 0) {
            key.room = 0;
        }
        byPos = true;
    }

    if (sSentThisFrame >= kMaxSentPerFrame) {
        return;
    }
    sSentThisFrame++;

    // Which AC collider of that actor was it (registration order)
    int ordinal = 0;
    CollisionCheckContext* ctx = &gPlayState->colChkCtx;
    for (int i = 0; i < ctx->colACCount; i++) {
        Collider* other = ctx->colAC[i];
        if (other == collider) {
            break;
        }
        if (other != nullptr && other->actor == target && (other->acFlags & AC_ON)) {
            ordinal++;
        }
    }

    HitEvent hit;
    hit.key = key;
    hit.col = ordinal;
    hit.elem = ElementIndexOf(collider, info);
    hit.dmgFlags = atInfo->toucher.dmgFlags;
    hit.effect = atInfo->toucher.effect;
    hit.damage = atInfo->toucher.damage;
    if (byPos) {
        hit.byPos = true;
        hit.px = static_cast<int32_t>(target->world.pos.x);
        hit.py = static_cast<int32_t>(target->world.pos.y);
        hit.pz = static_cast<int32_t>(target->world.pos.z);
    }

    Anchor::Instance->SendPacket_ActorDamage(hit);
    sStats.hitsSent++;
    CoopLog("sent hit %s col=%d elem=%d flags=%08X dmg=%u", KeyLabel(key).c_str(), hit.col, hit.elem,
            static_cast<unsigned>(hit.dmgFlags), static_cast<unsigned>(hit.damage));
}

// Called from the enemy-specific death code (OnEnemyDefeat / OnBossDefeat).
void OnLocalDefeat(void* actorPtr) {
    if (!SyncEnabled()) {
        return;
    }

    Actor* actor = static_cast<Actor*>(actorPtr);
    if (!IsCombatant(actor)) {
        return;
    }

    ActorKey key = MakeKey(actor);
    KillEvent kill;
    if (!key.IsValid()) {
        // An enemy created while playing (no index): announced with its kind and place
        if (key.scene < 0 || key.actorId < 0 || key.index >= 0 || actor->category != ACTORCAT_ENEMY) {
            return;
        }
        if (key.room < 0) {
            key.room = 0;
        }
        kill.byPos = true;
        kill.px = static_cast<int32_t>(actor->world.pos.x);
        kill.py = static_cast<int32_t>(actor->world.pos.y);
        kill.pz = static_cast<int32_t>(actor->world.pos.z);
        std::lock_guard<std::recursive_mutex> lock(sMutex);
        if (sRemoteRuntime.erase(actor) != 0) {
            return; // this very copy died because of the partner's hits / defeat: the partner knows, no echo
        }
        kill.key = key;
        Anchor::Instance->SendPacket_ActorDefeated(kill);
        sStats.killsSent++;
        CoopLog("sent defeat %s [by place %d,%d,%d]", KeyLabel(key).c_str(), kill.px, kill.py, kill.pz);
        return;
    }

    std::lock_guard<std::recursive_mutex> lock(sMutex);
    if (!sAnnounced.Add(key)) {
        return; // already communicated (or the partner is the one who told us)
    }

    kill.key = key;
    kill.isBoss = actor->category == ACTORCAT_BOSS;
    Anchor::Instance->SendPacket_ActorDefeated(kill);
    sStats.killsSent++;
    CoopLog("sent defeat %s%s", KeyLabel(key).c_str(), kill.isBoss ? " [boss]" : "");
}

// MARK: - Receiving (partner events -> local world)

// MARK: - Shared health (mode chosen by the host in the Anchor menu: room setting coopHealthMode)

// Our Link's health changed (damage, potion, heart...): tell the others, if the room shares health
void OnLocalHealthChange(int16_t amount) {
    if (amount == 0 || !SyncEnabled()) {
        return;
    }

    // The game reports this change itself, so the "watch the health value" healing detector must not count it again
    sHealth.Rebase(gSaveContext.health);

    uint8_t mode = Anchor::Instance->roomState.coopHealthMode;
    // A Link with a fairy in a bottle does not die: the fairy brings it back (and the fairy is shared, see below)
    bool dead = amount < 0 && gSaveContext.health <= 0 && !Inventory_HasSpecificBottle(ITEM_FAIRY);
    if (mode == HEALTH_INDEPENDENT || (mode == HEALTH_SHARED_DEATH && !dead)) {
        return;
    }

    if (dead) {
        sDeathAnnounced = true; // the death watch must not announce it a second time
    }
    Anchor::Instance->SendPacket_PlayerHealth(amount, dead);
    sStats.healthSent++;
    CoopLog("sent health change %d%s", static_cast<int>(amount), dead ? " (Link died)" : "");
}

// Healing that the game does not report through Health_ChangeBy (potions, the revival fairy, fountains: they refill the
// hearts through gSaveContext.healthAccumulator) is noticed by watching the health value, once per frame.
void TickHealing() {
    if (gPlayState == nullptr) {
        return;
    }
    Anchor* anchor = Anchor::Instance;
    if (!SyncEnabled() || anchor->roomState.coopHealthMode != HEALTH_SHARED) {
        sHealth.Rebase(gSaveContext.health);
        return;
    }

    int32_t heal = sHealth.Tick(gSaveContext.health, static_cast<int32_t>(gPlayState->gameplayFrames));
    if (heal > 0) {
        anchor->SendPacket_PlayerHealth(heal, false);
        sStats.healSent++;
        CoopLog("sent healing +%d (potion / fairy / fountain)", static_cast<int>(heal));
    }
}

// A partner's health change can be applied to our Link right now (not in a cutscene, getting an item, or already dead)
bool CanApplyRemoteHealthNow(const Player* self) {
    return self != nullptr && !Player_InBlockingCsMode(gPlayState, const_cast<Player*>(self)) &&
           !(self->stateFlags1 & (PLAYER_STATE1_IN_ITEM_CS | PLAYER_STATE1_GETTING_ITEM | PLAYER_STATE1_DEAD));
}

void HandleRemoteHealth(const nlohmann::json& payload) {
    int32_t delta = 0;
    bool kill = false;
    if (!Json::HealthFromJson(payload, delta, kill)) {
        sStats.badPackets++;
        SPDLOG_WARN("[Coop] malformed PLAYER_HEALTH packet ignored");
        return;
    }
    sStats.healthReceived++;

    if (!SyncEnabled()) {
        return;
    }
    uint8_t mode = Anchor::Instance->roomState.coopHealthMode;
    if (mode == HEALTH_INDEPENDENT || (mode == HEALTH_SHARED_DEATH && !kill)) {
        return;
    }

    // Not during cutscenes / item pickups / while already dead (same rule as the PvP damage packet)
    Player* self = GET_PLAYER(gPlayState);
    if (!CanApplyRemoteHealthNow(self)) {
        if (kill && self != nullptr && !(self->stateFlags1 & PLAYER_STATE1_DEAD)) {
            // The team failed: this Link must die as soon as the game allows it, not be forgotten
            sPendingTeamDeath = true;
            sPendingTeamDeathFrame = static_cast<int64_t>(gPlayState->gameplayFrames);
            CoopLog("team death is pending (cutscene / item / talking): applied as soon as possible");
        } else {
            CoopLog("ignored partner health change %d (cutscene / item / already dead)", static_cast<int>(delta));
        }
        return;
    }

    int32_t before = gSaveContext.health;
    int32_t after = kill ? 0 : ApplyHealthDelta(before, gSaveContext.healthCapacity, delta);
    // The partner's lethal hit was absorbed by the partner's fairy (not a death: kill is false). The fairy is shared,
    // so ours must not be used up a second time by this Link also "dying": stay alive on the last sliver of health. Our
    // copy of the fairy is removed by the partner's bottle packet, and the partner's revival heals both of us.
    if (!kill && after <= 0 && before > 0 && Inventory_HasSpecificBottle(ITEM_FAIRY)) {
        after = 1;
    }
    if (after == before) {
        return;
    }

    gSaveContext.health = static_cast<s16>(after);
    sHealth.Rebase(after); // already counted: the healing detector must not send it back
    if (kill) {
        sDeathAnnounced = true; // we die because the team failed: do not announce it back
    }
    if (after < before) {
        Actor_SetColorFilter(&self->actor, 0x4000, 0xFF, 0, 8); // the red flash of being hit
    }
    sStats.healthApplied++;
    CoopLog("partner's health change applied: %d -> %d%s", before, after, kill ? " (partner died)" : "");
}

// MARK: - Shared bottles
//
// Items are shared through GIVE_ITEM (a bottle, a heart piece... reaches every player). What was NOT shared is what is
// inside the bottles, and two players getting the same bottle at the same moment ended up with two. Both are handled here:
//  - a bottle whose contents changed (fairy used, potion drunk, a fairy / bug caught...) tells the partners (PLAYER_BOTTLE),
//    who apply the same change to one of their bottles (the pool of contents is shared, like the rest of the inventory)
//  - the bottle that both players get "at the same time" (same chest / same quest) counts once

namespace {

constexpr BottleIds kBottleIds = { static_cast<uint8_t>(ITEM_NONE), static_cast<uint8_t>(ITEM_BOTTLE),
                                   static_cast<uint8_t>(ITEM_LETTER_RUTO) };

int64_t NowMs() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch())
        .count();
}

bool ItemSharingEnabled() {
    Anchor* anchor = Anchor::Instance;
    return anchor != nullptr && anchor->isConnected && anchor->roomState.syncItemsAndFlags && gPlayState != nullptr &&
           anchor->IsSaveLoaded();
}

void ReadBottles(uint8_t out[kBottleSlots]) {
    for (int i = 0; i < kBottleSlots; i++) {
        out[i] = gSaveContext.inventory.items[SLOT_BOTTLE_1 + i];
    }
}

void ResyncBottleSnapshot() {
    ReadBottles(sBottleSnap);
    sBottleSnapValid = true;
}

std::string ItemLabel(uint8_t item) {
    try {
        return SohUtils::GetItemName(item);
    } catch (...) {
        return "item " + std::to_string(item);
    }
}

} // namespace

// Called every frame: look for bottles whose contents changed and tell the partners
void TickBottles() {
    if (!ItemSharingEnabled()) {
        sBottleSnapValid = false;
        return;
    }
    if (!sBottleSnapValid) {
        ResyncBottleSnapshot();
        return;
    }

    uint8_t cur[kBottleSlots];
    ReadBottles(cur);
    BottleChange changes[kBottleSlots];
    int n = DiffBottles(sBottleSnap, cur, kBottleIds, changes, kBottleSlots);
    std::memcpy(sBottleSnap, cur, sizeof(sBottleSnap));

    for (int i = 0; i < n; i++) {
        Anchor::Instance->SendPacket_PlayerBottle(changes[i].from, changes[i].to);
        sStats.bottleSent++;
        CoopLog("sent bottle change %s -> %s", ItemLabel(changes[i].from).c_str(), ItemLabel(changes[i].to).c_str());
    }
}

void ResyncBottles() {
    if (ItemSharingEnabled()) {
        ResyncBottleSnapshot();
    }
}

void BackupSave(int fileNum) {
    if (fileNum < 0 || fileNum > 2) {
        return;
    }
    auto last = sLastBackupMs.find(fileNum);
    const int64_t now = NowMs();
    if (!ShouldBackupSave(last != sLastBackupMs.end(), last != sLastBackupMs.end() ? last->second : 0, now)) {
        return; // already backed up a moment ago (e.g. the connection dropped and came back)
    }
    sLastBackupMs[fileNum] = now; // whatever happens below, do not retry in a loop
    try {
        // same path the game uses (SaveManager::GetFileName is private): <app folder>/Save/file<N>.sav
        std::filesystem::path src = std::filesystem::path(Ship::Context::GetPathRelativeToAppDirectory("Save")) /
                                    ("file" + std::to_string(fileNum + 1) + ".sav");
        if (!std::filesystem::exists(src)) {
            CoopLog("save backup skipped: %s does not exist yet", src.filename().string().c_str());
            return;
        }
        std::filesystem::path dir = src.parent_path() / "backup-coop";
        std::filesystem::create_directories(dir);

        char stamp[32];
        std::time_t now = std::time(nullptr);
        std::tm tmv{};
#ifdef _WIN32
        localtime_s(&tmv, &now);
#else
        localtime_r(&now, &tmv);
#endif
        std::strftime(stamp, sizeof(stamp), "%Y%m%d-%H%M%S", &tmv);

        std::filesystem::path dst = dir / BackupFileName(fileNum + 1, stamp);
        std::filesystem::copy_file(src, dst, std::filesystem::copy_options::skip_existing);
        sStats.savesBackedUp++;
        CoopLog("save backup: %s -> backup-coop/%s", src.filename().string().c_str(), dst.filename().string().c_str());
        Notification::Emit({ .message = "Save backed up before syncing with your team (Save/backup-coop)" });

        std::vector<std::string> names;
        for (const auto& entry : std::filesystem::directory_iterator(dir)) {
            names.push_back(entry.path().filename().string());
        }
        for (const std::string& old : BackupsToDelete(names, fileNum + 1, kSaveBackupsKept)) {
            std::filesystem::remove(dir / old);
        }
    } catch (const std::exception& e) {
        CoopLog("save backup FAILED: %s", e.what());
    }
}

void RequestBackupOnConnect() {
    sBackupOnConnect = true;
}

void ResyncFlags() {
    std::memcpy(sSnapEvent, gSaveContext.eventChkInf, sizeof(sSnapEvent));
    std::memcpy(sSnapItemGet, gSaveContext.itemGetInf, sizeof(sSnapItemGet));
    std::memcpy(sSnapInf, gSaveContext.infTable, sizeof(sSnapInf));
    sFlagSnapValid = true;
}

void NoteFlagSet(int flagType, int flag) {
    if (flagType == FLAG_EVENT_CHECK_INF) {
        MarkFlagKnown(sSnapEvent, kEventWords, flag);
    } else if (flagType == FLAG_ITEM_GET_INF) {
        MarkFlagKnown(sSnapItemGet, kItemGetWords, flag);
    } else if (flagType == FLAG_INF_TABLE) {
        MarkFlagKnown(sSnapInf, kInfWords, flag);
    }
}

void NoteFlagCleared(int flagType, int flag) {
    if (flagType == FLAG_EVENT_CHECK_INF) {
        MarkFlagCleared(sSnapEvent, kEventWords, flag);
    } else if (flagType == FLAG_ITEM_GET_INF) {
        MarkFlagCleared(sSnapItemGet, kItemGetWords, flag);
    } else if (flagType == FLAG_INF_TABLE) {
        MarkFlagCleared(sSnapInf, kInfWords, flag);
    }
}

// Every few frames: any quest flag that is now set but was not seen by the hooks is sent like a hooked one
void TickQuestFlags() {
    if (!ItemSharingEnabled()) {
        sFlagSnapValid = false;
        return;
    }
    if (!sFlagSnapValid) {
        ResyncFlags();
        return;
    }
    if (gPlayState->gameplayFrames % kFlagWatchIntervalFrames != 0) {
        return;
    }

    struct Watched {
        int type;
        uint16_t* snap;
        const uint16_t* cur;
        int count;
        const char* name;
    };
    const Watched watched[] = {
        { FLAG_EVENT_CHECK_INF, sSnapEvent, gSaveContext.eventChkInf, kEventWords, "eventChkInf" },
        { FLAG_ITEM_GET_INF, sSnapItemGet, gSaveContext.itemGetInf, kItemGetWords, "itemGetInf" },
        { FLAG_INF_TABLE, sSnapInf, gSaveContext.infTable, kInfWords, "infTable" },
    };
    for (const Watched& w : watched) {
        for (int flag : NewlySetFlags(w.snap, w.cur, w.count)) {
            Anchor::Instance->SendPacket_SetFlag(SCENE_ID_MAX, static_cast<s16>(w.type), static_cast<s16>(flag));
            sStats.flagsCaught++;
            CoopLog("quest flag %s 0x%X was set without the hooks noticing: sent to the team", w.name, flag);
        }
        std::memcpy(w.snap, w.cur, sizeof(uint16_t) * w.count); // also forgets cleared bits, so a re-set is seen again
    }
}

// Boss fight alert: a partner just entered a boss room. Nobody is dragged along: the message says how to join (the teleport
// button of the Anchor window), and the fight can be joined at any moment, in progress.
bool IsBossScene(int scene) {
    return scene == SCENE_DEKU_TREE_BOSS || scene == SCENE_DODONGOS_CAVERN_BOSS || scene == SCENE_JABU_JABU_BOSS ||
           scene == SCENE_FOREST_TEMPLE_BOSS || scene == SCENE_FIRE_TEMPLE_BOSS || scene == SCENE_WATER_TEMPLE_BOSS ||
           scene == SCENE_SPIRIT_TEMPLE_BOSS || scene == SCENE_SHADOW_TEMPLE_BOSS || scene == SCENE_GANONDORF_BOSS ||
           scene == SCENE_GANON_BOSS;
}

void TickBossAlert() {
    Anchor* anchor = Anchor::Instance;
    if (anchor == nullptr || gPlayState == nullptr || !anchor->IsSaveLoaded()) {
        return;
    }
    for (auto& [id, client] : anchor->clients) {
        if (client.self || !client.online || !client.isSaveLoaded) {
            sLastClientScene.erase(id);
            continue;
        }
        auto it = sLastClientScene.find(id);
        const int before = it != sLastClientScene.end() ? it->second : -1;
        sLastClientScene[id] = client.sceneNum;
        if (before != -1 && before != client.sceneNum && IsBossScene(client.sceneNum) &&
            client.sceneNum != gPlayState->sceneNum) {
            Notification::Emit({ .prefix = client.name,
                                 .message = "started a boss fight (" + SohUtils::GetSceneName(client.sceneNum) +
                                            "): use the teleport button to join",
                                 .suffix = "" });
            CoopLog("partner %s entered a boss room (scene %d)", client.name.c_str(), static_cast<int>(client.sceneNum));
        }
    }
}

// The team failed while our Link could not die yet: apply it as soon as it can (once per frame)
void TickTeamDeath() {
    if (!sPendingTeamDeath) {
        return;
    }
    Anchor* anchor = Anchor::Instance;
    Player* self = gPlayState != nullptr ? GET_PLAYER(gPlayState) : nullptr;
    const uint8_t mode = anchor != nullptr ? anchor->roomState.coopHealthMode : 0;
    const bool expired = gPlayState == nullptr ||
                         static_cast<int64_t>(gPlayState->gameplayFrames) - sPendingTeamDeathFrame > 20 * 120;
    if (expired || !SyncEnabled() || mode == HEALTH_INDEPENDENT || self == nullptr ||
        (self->stateFlags1 & PLAYER_STATE1_DEAD)) {
        sPendingTeamDeath = false; // too late, the room changed its rule, or this Link is already dead
        return;
    }
    if (!CanApplyRemoteHealthNow(self)) {
        return;
    }
    sPendingTeamDeath = false;
    CoopLog("pending team death applied: %d -> 0", static_cast<int>(gSaveContext.health));
    sDeathAnnounced = true;
    gSaveContext.health = 0;
    sHealth.Rebase(0);
    sStats.healthApplied++;
}

// Safety net for a death that did not go through Health_ChangeBy: the game-over sequence for a REAL death (not a fairy
// revival) is running, and the team has not been told yet.
void TickDeathWatch() {
    Anchor* anchor = Anchor::Instance;
    if (gPlayState == nullptr || anchor == nullptr || !SyncEnabled() ||
        anchor->roomState.coopHealthMode == HEALTH_INDEPENDENT) {
        sDeathAnnounced = false;
        return;
    }
    const auto state = gPlayState->gameOverCtx.state;
    const bool realDeath = state >= GAMEOVER_DEATH_START && state < GAMEOVER_REVIVE_START;
    if (!realDeath) {
        if (gSaveContext.health > 0) {
            sDeathAnnounced = false; // alive again (fairy revival, new life): the next death counts
        }
        return;
    }
    if (sDeathAnnounced) {
        return;
    }
    sDeathAnnounced = true;
    anchor->SendPacket_PlayerHealth(-1, true);
    sStats.healthSent++;
    CoopLog("sent health change -1 (Link died: noticed by the death watch)");
}

void TickHeartsButton(); // partner hearts, further down
namespace {
void TickWorld(); // scenery and bombs, further down
void TickHostWorld();
void TickProbe();
}

void OnFrame() {
    if (Anchor::Instance == nullptr || gPlayState == nullptr) {
        return;
    }
    if (sBackupOnConnect && Anchor::Instance->IsSaveLoaded()) {
        sBackupOnConnect = false;
        BackupSave(gSaveContext.fileNum);
    }
    TickBossAlert();
    TickTeamDeath();
    TickDeathWatch();
    TickBottles();
    TickQuestFlags();
    TickHealing();
    TickHeartsButton();
    TickHostWorld();
    TickWorld();
    TickProbe();
}

// An item was handed to our Link (Item_Give). `fromPartner` = it is the replay of a GIVE_ITEM packet.
// Returns true when it was a duplicate empty bottle that has just been taken back (do not announce it to the partners).
bool OnItemReceived(bool isEmptyBottle, bool fromPartner) {
    if (!ItemSharingEnabled()) {
        return false;
    }

    // The bottle snapshot taken last frame tells which slot the new bottle went to
    uint8_t before[kBottleSlots] = { 0xFF, 0xFF, 0xFF, 0xFF };
    bool hadSnapshot = sBottleSnapValid;
    std::memcpy(before, sBottleSnap, sizeof(before));

    bool takenBack = false;
    if (isEmptyBottle && !fromPartner) {
        if (sBottleGrants.CollapseLocal(NowMs())) {
            if (hadSnapshot) {
                for (int i = kBottleSlots - 1; i >= 0; i--) {
                    if (before[i] == kBottleIds.none && gSaveContext.inventory.items[SLOT_BOTTLE_1 + i] == kBottleIds.empty) {
                        gSaveContext.inventory.items[SLOT_BOTTLE_1 + i] = kBottleIds.none;
                        takenBack = true;
                        break;
                    }
                }
            }
            sStats.bottleCollapsed++;
            CoopLog("got a bottle the partner had just received too: counted once%s",
                    takenBack ? " (the second bottle was taken back)" : " (could not tell which one to take back)");
            if (takenBack) {
                Notification::Emit({ .message = "Bottle already received from your partner: counted once" });
            }
        } else {
            sBottleGrants.NoteLocal(NowMs());
        }
    }

    // Item_Give may have filled a bottle (milk, potion...): that already travels in GIVE_ITEM, so it is not a "change"
    ResyncBottleSnapshot();
    return takenBack;
}

// A partner's GIVE_ITEM for an empty bottle arrived. Returns true when we just got that same bottle ourselves.
bool OnPartnerBottleGrant() {
    if (!ItemSharingEnabled()) {
        return false;
    }
    if (sBottleGrants.CollapseRemote(NowMs())) {
        sStats.bottleCollapsed++;
        CoopLog("partner's bottle ignored: we had just received the same one");
        return true;
    }
    sBottleGrants.NoteRemote(NowMs());
    return false;
}

void HandleRemoteBottle(const nlohmann::json& payload) {
    uint8_t from = 0, to = 0;
    if (!Json::BottleFromJson(payload, from, to) || !BottleChangeValid(from, to, kBottleIds)) {
        sStats.badPackets++;
        SPDLOG_WARN("[Coop] malformed PLAYER_BOTTLE packet ignored");
        return;
    }
    sStats.bottleReceived++;

    if (!ItemSharingEnabled()) {
        return;
    }

    uint8_t items[kBottleSlots];
    ReadBottles(items);
    int slot = FindBottleSlot(items, from);
    if (slot < 0) {
        // Nothing like that in our bottles (we already used it, or never had it): nothing to do
        sStats.bottleIgnored++;
        CoopLog("partner's bottle change %s -> %s ignored (no such bottle here)", ItemLabel(from).c_str(),
                ItemLabel(to).c_str());
        return;
    }

    const int absSlot = SLOT_BOTTLE_1 + slot;
    gSaveContext.inventory.items[absSlot] = to;
    // Same bottle on a C button / D-pad: update what is equipped and its icon (what Inventory_ConsumeFairy does)
    for (int j = 1; j < ARRAY_COUNT(gSaveContext.equips.buttonItems) && j - 1 < ARRAY_COUNT(gSaveContext.equips.cButtonSlots);
         j++) {
        if (gSaveContext.equips.cButtonSlots[j - 1] == absSlot && gSaveContext.equips.buttonItems[j] == from) {
            gSaveContext.equips.buttonItems[j] = to;
            Interface_LoadItemIcon1(gPlayState, j);
        }
    }
    sBottleSnap[slot] = to; // applied from the partner: not a local change, do not send it back
    sStats.bottleApplied++;
    CoopLog("partner's bottle change applied: %s -> %s (bottle %d)", ItemLabel(from).c_str(), ItemLabel(to).c_str(),
            slot + 1);

    uint32_t clientId = payload.value("clientId", 0u);
    auto it = Anchor::Instance->clients.find(clientId);
    if (it != Anchor::Instance->clients.end()) {
        if (to == kBottleIds.empty) {
            Notification::Emit({ .prefix = it->second.name, .message = "used", .suffix = ItemLabel(from) });
        } else if (from == kBottleIds.empty) {
            Notification::Emit({ .prefix = it->second.name, .message = "bottled", .suffix = ItemLabel(to) });
        }
    }
}

void HandleRemoteState(const nlohmann::json& payload) {
    int32_t scene = 0, room = 0;
    std::vector<StateEntry> entries;
    if (!Json::StatesFromJson(payload, scene, room, entries)) {
        sStats.badPackets++;
        SPDLOG_WARN("[Coop] malformed ACTOR_STATE packet ignored");
        return;
    }
    sStats.statesReceived++;
    if (!FromSameInstance(payload)) {
        sStats.otherAgeIgnored++;
        return;
    }

    if (!SyncEnabled() || !SyncPositionsEnabled() || scene != gPlayState->sceneNum ||
        room != gPlayState->roomCtx.curRoom.num) {
        return;
    }

    uint32_t from = 0;
    if (payload.contains("clientId") && payload.at("clientId").is_number_unsigned()) {
        from = payload.at("clientId").get<uint32_t>();
    }

    std::lock_guard<std::recursive_mutex> lock(sMutex);
    if (sPuppets.size() > 1024) {
        sPuppets.clear(); // cannot happen with real rooms; keeps memory bounded whatever arrives
    }
    int64_t frame = static_cast<int64_t>(gPlayState->gameplayFrames);
    sLastStateFrame[from] = frame; // this player is simulating the room (see UpdateOwnership)
    for (const StateEntry& entry : entries) {
        ActorKey key;
        key.scene = scene;
        key.room = room;
        key.actorId = entry.actorId;
        key.index = entry.index;
        PuppetState& state = sPuppets[key];
        state.x = entry.x;
        state.y = entry.y;
        state.z = entry.z;
        state.rotY = entry.rotY;
        state.shapeRotY = entry.shapeRotY;
        state.health = entry.health;
        state.fromClientId = from;
        state.receivedFrame = frame;
    }
}

// Runs right after each actor's update. On a device that does not own the room's enemies, the enemy keeps its own
// behaviour but is pulled to where the owner says it is.
void OnActorUpdated(void* actorPtr) {
    if (!sPuppetRoom || gPlayState == nullptr) {
        return;
    }

    Actor* actor = static_cast<Actor*>(actorPtr);
    if (actor == nullptr || !IsCombatant(actor) || !PositionsSyncedFor(actor)) {
        return;
    }

    ActorKey key = MakeKey(actor);
    if (!key.IsValid()) {
        return;
    }

    std::lock_guard<std::recursive_mutex> lock(sMutex);
    auto it = sPuppets.find(key);
    if (it == sPuppets.end()) {
        return;
    }
    const PuppetState& state = it->second;
    if (state.fromClientId != sOwnerId ||
        static_cast<int64_t>(gPlayState->gameplayFrames) - state.receivedFrame > kStateStaleFrames) {
        return; // not the owner's word, or old news: behave on our own
    }

    float dx = state.x - actor->world.pos.x;
    float dy = state.y - actor->world.pos.y;
    float dz = state.z - actor->world.pos.z;
    if (PuppetShouldSnap(dx, dy, dz)) {
        actor->world.pos.x = state.x;
        actor->world.pos.y = state.y;
        actor->world.pos.z = state.z;
    } else {
        actor->world.pos.x = StepToward(actor->world.pos.x, state.x);
        actor->world.pos.y = StepToward(actor->world.pos.y, state.y);
        actor->world.pos.z = StepToward(actor->world.pos.z, state.z);
    }
    actor->world.rot.y = static_cast<s16>(StepAngle(actor->world.rot.y, state.rotY));
    actor->shape.rot.y = static_cast<s16>(StepAngle(actor->shape.rot.y, state.shapeRotY));
    // Catch up with the owner's life (joining a fight in progress): only ever lower it, never past what the owner has
    if (ShouldCatchUpHealth(actor->colChkInfo.health, state.health)) {
        CoopLog("catching up with the owner's life: %s %u -> %d", KeyLabel(key).c_str(),
                static_cast<unsigned>(actor->colChkInfo.health), static_cast<int>(state.health));
        actor->colChkInfo.health = static_cast<u8>(state.health);
        sStats.healthCaughtUp++;
    }
    sStats.puppetFrames++;
}

void HandleRemoteDamage(const nlohmann::json& payload) {
    HitEvent hit;
    if (!Json::HitFromJson(payload, hit)) {
        sStats.badPackets++;
        SPDLOG_WARN("[Coop] malformed ACTOR_DAMAGE packet ignored");
        return;
    }
    if (payload.contains("clientId") && payload.at("clientId").is_number_unsigned()) {
        hit.fromClientId = payload.at("clientId").get<uint32_t>();
    }

    sStats.hitsReceived++;
    if (!FromSameInstance(payload)) {
        sStats.otherAgeIgnored++;
        return;
    }
    if (!SyncEnabled() || hit.key.scene != gPlayState->sceneNum) {
        return;
    }

    std::lock_guard<std::recursive_mutex> lock(sMutex);
    if (PushBounded(sHits, hit, kMaxPendingHits)) {
        SPDLOG_WARN("[Coop] pending hit queue full, dropped the oldest");
    }
    CoopLog("recv hit from #%u %s flags=%08X dmg=%u", static_cast<unsigned>(hit.fromClientId),
            KeyLabel(hit.key).c_str(), static_cast<unsigned>(hit.dmgFlags), static_cast<unsigned>(hit.damage));
}

void HandleRemoteDefeated(const nlohmann::json& payload) {
    KillEvent kill;
    if (!Json::KillFromJson(payload, kill)) {
        sStats.badPackets++;
        SPDLOG_WARN("[Coop] malformed ACTOR_DEFEATED packet ignored");
        return;
    }
    if (payload.contains("clientId") && payload.at("clientId").is_number_unsigned()) {
        kill.fromClientId = payload.at("clientId").get<uint32_t>();
    }

    sStats.killsReceived++;
    if (!FromSameInstance(payload)) {
        sStats.otherAgeIgnored++;
        return;
    }
    if (!SyncEnabled()) {
        return;
    }

    std::lock_guard<std::recursive_mutex> lock(sMutex);
    if (kill.byPos) {
        // An enemy created while playing: the nearest copy of that kind here dies (nothing to remember if it is not here)
        if (kill.key.scene == gPlayState->sceneNum &&
            FindActorFor(kill.key, true, kill.px, kill.py, kill.pz) != nullptr) {
            PushBounded(sKills, kill, kMaxPendingKills);
            CoopLog("recv defeat from #%u %s [by place %d,%d,%d] -> making the nearest copy die",
                    static_cast<unsigned>(kill.fromClientId), KeyLabel(kill.key).c_str(), kill.px, kill.py, kill.pz);
        }
        return;
    }
    if (!sAnnounced.Add(kill.key)) {
        CoopLog("recv defeat %s (already known)", KeyLabel(kill.key).c_str());
        return;
    }

    if (kill.key.scene == gPlayState->sceneNum) {
        if (FindActor(kill.key) != nullptr) {
            PushBounded(sKills, kill, kMaxPendingKills);
            CoopLog("recv defeat from #%u %s%s -> making the local copy die", static_cast<unsigned>(kill.fromClientId),
                    KeyLabel(kill.key).c_str(), kill.isBoss ? " [boss]" : "");
            return;
        }
        if (kill.key.room == gPlayState->roomCtx.curRoom.num) {
            CoopLog("recv defeat %s (local copy already gone)", KeyLabel(kill.key).c_str());
            return;
        }
    }

    // The enemy is not loaded here (other room / scene). If it spawns later, remove it then. Bosses are left to the
    // regular flag sync of Anchor (their defeat flags), they are never removed silently.
    if (!kill.isBoss) {
        sRemoteDead.Add(kill.key);
        CoopLog("recv defeat %s (not loaded here, remembered)", KeyLabel(kill.key).c_str());
    }
}

// MARK: - World: scenery (grass, pots, rocks, crates...) and bombs
//
// Scenery is not an enemy: nothing in the game reports "this pot was broken". Two pieces make it work:
//  * the engine tells us which actor is running its own update (gCoopUpdatingActor), so an Actor_Kill that happens inside
//    the actor's own update is a break, while one made by a spawner (grass clusters despawn when you walk away) or by the
//    room unloading is not;
//  * a partner's break is replayed on our copy by injecting an explosive hit into its collider (it breaks with its own
//    sound, fragments and drops); if that does not break it, the copy is simply removed.
// Bombs and bombchus thrown / placed by a player are spawned on the partner's device with the same fuse left, so the
// explosion and everything it breaks (walls, enemies, scenery, switches) happens on both screens.

namespace {

struct PendingScenery {
    SceneryKey key;
    int frames = 0;
    uint32_t dmg = 0; // the damage type of the hit that broke it over there (0 = unknown)
};

struct GhostRequest {
    int32_t actorId = 0;
    float x = 0, y = 0, z = 0;
    int16_t rotY = 0;
    float speed = 0, velY = 0;
    int16_t timer = 0;
    uint32_t netId = 0; // network number of the bomb (the same on every device)
    int mode = 0;       // 0 = a new bomb, 1 = a partner threw it again (move our copy), 2 = a partner picked it up
    uint32_t from = 0;  // the partner's client id
};

struct TrackedBlock {
    int32_t index = -1;
    int32_t ix = 0, iy = 0, iz = 0;
    int32_t lastX = 0, lastY = 0, lastZ = 0; // where it was when we last told / were told
    int64_t appliedSeq = 0;
};

// Moving / spinning mechanisms (platforms, lifts, fans, rollers, guillotines...): found by watching what moves.
struct MotionTrack {
    int64_t age = 0; // updates this mechanism has had since we first saw it (the phase of its cycle, for deterministic ones)
    int extra = 0;   // updates to run on top of the normal one (we are behind the owner's copy)
    int skip = 0;    // normal updates to skip (we are ahead)
    int32_t index = -1;
    int32_t ix = 0, iy = 0, iz = 0; // where it spawned (and its index in the room's actor list): identity
    Vec3f prevPos = { 0, 0, 0 };
    Vec3s prevRot = { 0, 0, 0 };
    Vec3s prevShape = { 0, 0, 0 };
    int64_t movedFrame = -1000;
    int64_t appliedFrame = 0;
};

struct MotionNews {
    bool claim = false;  // sent by somebody standing on it (not by the owner of the room)
    uint32_t from = 0;
    int64_t age = 0;
    bool active = false; // the owner sees it moving: its age means something
    float x = 0, y = 0, z = 0;
    int16_t rot[3] = { 0, 0, 0 };
    int16_t shape[3] = { 0, 0, 0 };
    int64_t frame = 0; // when it arrived
};

struct TrackedTorch {
    int32_t index = -1;
    int32_t ix = 0, iy = 0, iz = 0;
    int16_t lastTimer = 0;
    int64_t appliedSeq = 0;
};

// Spider webs (Deku Tree): kind 2 = the floor web began to stretch (somebody jumped on it from high), kind 3 = a web began
// to burn (a, b, c = where the fire started)
struct TrackedWeb {
    int32_t index = -1;
    int32_t ix = 0, iy = 0, iz = 0;
    int state = 0; // 0 = idle, 1 = stretching until it tears, 2 = burning
    int64_t appliedStretch = 0;
    int64_t appliedBurn = 0;
};

// Collapsing platforms (Obj_Lift): kind 4, a = 1 it began to shake, 2 it fell at once
struct TrackedLift {
    int32_t index = -1;
    int32_t ix = 0, iy = 0, iz = 0;
    int state = 0; // 0 = waiting, 1 = shaking, 2 = falling
    int64_t appliedSeq = 0;
};

constexpr int64_t kSceneryMemoryMs = 45000; // a partner's break is remembered this long for copies not loaded yet
constexpr size_t kMaxSceneryMemory = 1024;
constexpr int64_t kObjectMemoryMs = 600000; // a partner's push / torch news is kept 10 minutes
constexpr size_t kMaxObjectNews = 256;
constexpr size_t kMaxGhostRequests = 8;
constexpr int kSceneryInjectFrames = 20;      // frames spent trying to break the copy through its collider
constexpr float kSceneryFarDistance = 650.0f; // beyond this its collider is not registered: just remove it

SceneryMemory sSceneryDead(kSceneryMemoryMs, kMaxSceneryMemory);
std::vector<PendingScenery> sSceneryPending;
std::vector<GhostRequest> sGhostRequests;
std::map<Actor*, uint32_t> sBombNet; // network number of every bomb we know (our own once announced, partners' copies)
uint32_t sBombCounter = 0;
std::map<Actor*, BombTrack> sBombs;
ObjectNewsStore sObjectNews(kObjectMemoryMs, kMaxObjectNews);
int sMotionPackets = 0;
std::map<Actor*, TrackedBlock> sBlocks;
std::map<Actor*, TrackedTorch> sTorches;
std::map<Actor*, TrackedWeb> sWebs;
std::map<Actor*, TrackedLift> sLifts;
std::map<Actor*, MotionTrack> sMotion;
std::map<std::array<int32_t, 5>, MotionNews> sMotionNews; // (actor id, index, spawn x, y, z) -> where the owner has it
int sMotionTick = 0;
int sPhaseBudget = 0;       // extra updates still allowed this frame (all mechanisms together)
int sMotionLogged = 0;
constexpr int kPhaseBudgetPerFrame = 60;
constexpr int kMotionSendEveryFrames = 4;   // 5 packets per second
constexpr int kMotionActiveFrames = 40;     // a mechanism that moved this recently is sent
constexpr size_t kMaxMotionEntries = 64;
constexpr float kMotionSnapEpsilon = 0.5f;  // closer than this: leave it alone
constexpr int kBlockMoveEpsilon = 2;
constexpr int kMotionIdleEvery = 10;        // every 10th packet also carries the mechanisms that are standing still
std::set<Actor*> sKusaIntact; // grass seen not cut at the last check (to notice the cut stump)
std::set<Actor*> sKanbanIntact;

// Boss phases: what the owner says about each boss (by actor id and index), and what we noticed about our copies
struct BossPhaseNews {
    int action = -1;
    int64_t frame = 0;
    int timer = -1; // the owner's countdown to its next action and skeleton frame * 100 (-1 = not sent)
    int anim = -1;
};
struct BossTrack {
    int lastSent = -2;
    int64_t lastSendFrame = -1000;
    int lastSeen = -2;        // phase of our copy at the last check
    int64_t outOfStepSinceMs = 0;
    bool outOfStepLogged = false;
    int64_t lastForceMs = 0;  // when our copy was last put in the owner's phase (no more often than kBossForceCooldownMs)
};
std::map<std::array<int32_t, 2>, BossPhaseNews> sBossNews; // (actor id, index) -> the owner's phase
std::map<Actor*, BossTrack> sBossTracks;
constexpr int kBossBeaconEveryFrames = 40; // the owner repeats its phase every 2 s even if it did not change
constexpr int64_t kBossOutOfStepMs = 2000;
constexpr int64_t kBossForceMs = 250; // a Gohma copy stuck this long in another phase than the owner's is forced into it
constexpr int64_t kBossForceNeighborMs = 600; // ...unless the two phases are neighbours in its cycle (a frame or two apart)
constexpr int64_t kBossForceCooldownMs = 1000; // after a forced phase the copy runs on its own for at least this long (no flicker)
constexpr int64_t kBossForceOtherMs = 600;     // the other bosses (generated setups): their cycles are not known one by one

bool BossPhaseMatchEnabled() {
    return CVarGetInteger(CVAR_REMOTE_ANCHOR("Coop.BossPhaseMatch"), 1) != 0;
}

// Gohma phases that follow one another in its own logic (positions in the action list of BossActions.inc): our copy being one
// step ahead of / behind the owner's is the normal lag between two devices, not a copy that is lost.
bool GomaPhasesAreNeighbors(int a, int b) {
    static const int kPairs[][2] = {
        { 10, 14 }, { 14, 15 }, { 15, 16 }, { 16, 2 }, { 2, 10 },  // floor: main -> posture -> prepare -> attack -> idle -> main
        { 10, 8 },  { 8, 9 },   { 9, 7 },   { 7, 6 },  { 6, 3 },   // wall climb and ceiling: eggs
        { 3, 9 },   { 3, 4 },   { 4, 11 },  { 11, 10 },            // fall back to the floor
        { 5, 12 },  { 12, 13 }, { 13, 10 }, { 13, 17 }, { 17, 10 } // struck down, stunned, damaged
    };
    for (const auto& pair : kPairs) {
        if ((pair[0] == a && pair[1] == b) || (pair[0] == b && pair[1] == a)) {
            return true;
        }
    }
    return false;
}
constexpr int kKanbanSign = 0; // ENKANBAN_SIGN, an enum local to z_en_kanban.c (the first value)
std::map<Actor*, uint32_t> sHitObjects; // scenery / background actors our attacks hit last frame -> the damage type
struct BombHold {
    uint32_t clientId = 0;
    int64_t sinceMs = 0;
};
std::map<uint32_t, BombHold> sBombHeldBy; // network number of a bomb -> the partner who is carrying it

void ResetWorldState() {
    sSceneryDead.Clear();
    sSceneryPending.clear();
    sGhostRequests.clear();
    sBombNet.clear();
    sBombs.clear();
    sKusaIntact.clear();
    sKanbanIntact.clear();
    sBombHeldBy.clear();
    sBossNews.clear();
    sBossTracks.clear();
    sObjectNews.Clear();
    sBlocks.clear();
    sTorches.clear();
    sWebs.clear();
    sLifts.clear();
    sMotion.clear();
    sMotionNews.clear();
}

bool PhaseLockEnabled() {
    return CVarGetInteger(CVAR_REMOTE_ANCHOR("Coop.PhaseLock"), 1) != 0;
}

bool WorldShareEnabled() {
    return CVarGetInteger(CVAR_REMOTE_ANCHOR("Coop.ShareWorld"), 1) != 0;
}

bool WorldSyncActive() {
    Anchor* anchor = Anchor::Instance;
    return anchor != nullptr && anchor->isConnected && WorldShareEnabled() && gPlayState != nullptr &&
           anchor->IsSaveLoaded();
}

bool IsSceneryId(int32_t id) {
    switch (id) {
        case ACTOR_EN_KUSA:
        case ACTOR_OBJ_TSUBO:
        case ACTOR_EN_ISHI:
        case ACTOR_OBJ_KIBAKO:
        case ACTOR_OBJ_KIBAKO2:
        case ACTOR_OBJ_COMB:
        case ACTOR_EN_BOMBF:
        case ACTOR_OBJ_BOMBIWA:
        case ACTOR_OBJ_HAMISHI:
        case ACTOR_EN_KANBAN:
        // Audit of the 257 scenery / background / action actors (the ones that have AC_HIT and Actor_Kill): these break by a
        // hit. Left out on purpose (not breakables): En_Niw, En_Nutsball, En_G_Switch, En_Si, En_Wonder_Item, Item_Shield,
        // En_Reeba, En_Dnt_Nomal, En_Honotrap, En_Gs, En_Yabusame_Mark, En_Syateki_Niw, Shot_Sun, Demo_Kekkai, Bg_Po_Event,
        // Bg_Bdan_Switch, Obj_Lightswitch, Bg_Gnd_Soulmeiro, Bg_Jya_Ironobj, Bg_Mori_Hashigo, Bg_Haka_Trap.
        case ACTOR_BG_BREAKWALL:
        case ACTOR_BG_HAKA_TUBO:
        case ACTOR_BG_HAKA_ZOU:
        case ACTOR_BG_HIDAN_DALM:
        case ACTOR_BG_HIDAN_HAMSTEP:
        case ACTOR_BG_ICE_SHELTER:
        case ACTOR_BG_ICE_TURARA:
        case ACTOR_BG_JYA_BOMBIWA:
        case ACTOR_BG_JYA_MEGAMI:
        case ACTOR_BG_MIZU_BWALL:
        case ACTOR_BG_SPOT08_BAKUDANKABE:
        case ACTOR_BG_SPOT11_BAKUDANKABE:
        case ACTOR_BG_SPOT16_BOMBSTONE:
        case ACTOR_BG_SPOT18_BASKET:
        case ACTOR_EN_TUBO_TRAP:
        case ACTOR_EN_WOOD02:
        case ACTOR_OBJ_ICE_POLY:
            return true;
        default:
            return false;
    }
}

SceneryKey SceneryKeyOf(const Actor* actor) {
    SceneryKey key;
    key.scene = gPlayState->sceneNum;
    key.actorId = actor->id;
    key.x = static_cast<int32_t>(std::lround(actor->home.pos.x));
    key.y = static_cast<int32_t>(std::lround(actor->home.pos.y));
    key.z = static_cast<int32_t>(std::lround(actor->home.pos.z));
    key.index = GetActorListIndex(actor);
    return key;
}

bool SceneryIsDead(const SceneryKey& key) {
    return sSceneryDead.IsDead(key);
}

void SceneryMarkDead(const SceneryKey& key, int32_t room) {
    sSceneryDead.Mark(key, NowMs(), room);
}

Actor* FindSceneryActor(const SceneryKey& key) {
    if (gPlayState == nullptr || gPlayState->sceneNum != key.scene) {
        return nullptr;
    }
    for (size_t category = 0; category < ARRAY_COUNT(gPlayState->actorCtx.actorLists); category++) {
        for (Actor* actor = gPlayState->actorCtx.actorLists[category].head; actor != nullptr; actor = actor->next) {
            if (actor->update == nullptr || actor->id != key.actorId) {
                continue;
            }
            if (!IsSceneryId(actor->id)) {
                continue; // only the listed scenery can be broken by a partner (never an enemy or an NPC)
            }
            if (actor->id == ACTOR_EN_KANBAN && actor->params == ENKANBAN_PIECE) {
                continue; // a flying piece of a broken sign, not the sign
            }
            if (SceneryMatches(SceneryKeyOf(actor), key)) {
                return actor;
            }
        }
    }
    return nullptr;
}

void AnnounceScenery(const Actor* actor, uint32_t dmg = 0) {
    SceneryKey key = SceneryKeyOf(actor);
    if (SceneryIsDead(key)) {
        return; // a partner's break being replayed here (or already announced)
    }
    Anchor::Instance->SendPacket_SceneryBreak(key.scene, gPlayState->roomCtx.curRoom.num, key.actorId, key.index,
                                              key.x, key.y, key.z, dmg);
    sStats.sceneryOut++;
    CoopLog("sent scenery break actor=0x%X at (%d,%d,%d)", key.actorId, key.x, key.y, key.z);
}

uint16_t BreakSfxFor(int32_t actorId) {
    switch (actorId) {
        case ACTOR_EN_KUSA:
        case ACTOR_EN_WOOD02:
            return NA_SE_EV_PLANT_BROKEN;
        case ACTOR_OBJ_TSUBO:
        case ACTOR_BG_HAKA_TUBO:
        case ACTOR_EN_TUBO_TRAP:
            return NA_SE_EV_POT_BROKEN;
        case ACTOR_OBJ_KIBAKO:
        case ACTOR_OBJ_KIBAKO2:
        case ACTOR_OBJ_COMB:
            return NA_SE_EV_WOODBOX_BREAK;
        case ACTOR_EN_ISHI:
        case ACTOR_OBJ_BOMBIWA:
        case ACTOR_OBJ_HAMISHI:
            return NA_SE_EV_ROCK_BROKEN;
        default:
            return NA_SE_EV_WALL_BROKEN;
    }
}

// Grass bushes that are cut leave a stump (the actor stays): its "destroyed" flag is the only sign. Only a flag that
// appears on an actor we saw intact counts (grass spawners create some of them already cut).
void TickGrassStumps() {
    if ((gPlayState->gameplayFrames & 1) != 0) {
        return;
    }
    std::set<Actor*> intact;
    for (Actor* actor = gPlayState->actorCtx.actorLists[ACTORCAT_PROP].head; actor != nullptr; actor = actor->next) {
        if (actor->id != ACTOR_EN_KUSA || actor->update == nullptr) {
            continue;
        }
        if (!(actor->flags & ACTOR_FLAG_GRASS_DESTROYED)) {
            intact.insert(actor);
        } else if (sKusaIntact.count(actor) != 0 && actor->init == nullptr) {
            AnnounceScenery(actor);
        }
    }
    sKusaIntact.swap(intact);
}

uint32_t NewBombNetId() {
    return BombNetId(Anchor::Instance->ownClientId, ++sBombCounter);
}

// A sign that gets cut flies into pieces and comes back together: the sign itself is not killed, so the change of its
// state is what tells us (a piece being removed later is not the sign breaking).
void TickKanban() {
    std::set<Actor*> intact;
    for (Actor* actor = gPlayState->actorCtx.actorLists[ACTORCAT_PROP].head; actor != nullptr; actor = actor->next) {
        if (actor->id != ACTOR_EN_KANBAN || actor->update == nullptr || actor->init != nullptr ||
            actor->params == ENKANBAN_PIECE) {
            continue;
        }
        if (reinterpret_cast<EnKanban*>(actor)->actionState == kKanbanSign) {
            intact.insert(actor);
        } else if (sKanbanIntact.count(actor) != 0) {
            AnnounceScenery(actor);
        }
    }
    sKanbanIntact.swap(intact);
}

void SendBomb(const Actor* bomb, int32_t timer, uint32_t netId, int mode) {
    Anchor::Instance->SendPacket_BombSpawn(
        gPlayState->sceneNum, bomb->id, static_cast<int32_t>(bomb->world.pos.x),
        static_cast<int32_t>(bomb->world.pos.y), static_cast<int32_t>(bomb->world.pos.z), bomb->world.rot.y,
        static_cast<int32_t>(bomb->speedXZ * 100.0f), static_cast<int32_t>(bomb->velocity.y * 100.0f), timer, netId,
        mode);
    sStats.bombsOut++;
    CoopLog("sent %s #%X %s at (%d,%d,%d) fuse=%d", bomb->id == ACTOR_EN_BOM ? "bomb" : "bombchu",
            static_cast<unsigned>(netId), mode == 2 ? "picked up" : (mode == 1 ? "thrown again" : "thrown"),
            static_cast<int>(bomb->world.pos.x),
            static_cast<int>(bomb->world.pos.y), static_cast<int>(bomb->world.pos.z), static_cast<int>(timer));
}

// Bombs our Link throws or places, and bombchus he launches. A bomb is announced every time it leaves his hands: the
// first time the partners get a copy (with a network number), the next times their copy is moved to where he threw it.
// This also covers a partner's bomb that our Link picks up and throws: it has a network number from the start.
void TickBombs() {
    Player* player = GET_PLAYER(gPlayState);
    std::map<Actor*, BombTrack> next;
    std::map<Actor*, uint32_t> nextNet;
    const bool inBowlingAlley = gPlayState->sceneNum == SCENE_BOMBCHU_BOWLING_ALLEY;

    for (Actor* actor = gPlayState->actorCtx.actorLists[ACTORCAT_EXPLOSIVE].head; actor != nullptr;
         actor = actor->next) {
        if (actor->update == nullptr) {
            continue;
        }
        uint32_t net = 0;
        auto netIt = sBombNet.find(actor);
        if (netIt != sBombNet.end()) {
            net = netIt->second;
            nextNet[actor] = net;
        }

        if (actor->id == ACTOR_EN_BOM && actor->params == BOMB_BODY) {
            BombTrack tracked;
            auto it = sBombs.find(actor);
            if (it != sBombs.end()) {
                tracked = it->second;
            } else {
                tracked.announced = net != 0; // a partner's copy: the partners already know this bomb
            }
            const bool held = player != nullptr && actor->parent == &player->actor;
            const int32_t timer = reinterpret_cast<EnBom*>(actor)->timer;

            // A partner is carrying this bomb: our copy follows his hand (so nobody else grabs it, and if it blows up in
            // his hand it blows up where he is)
            auto holdIt = net != 0 ? sBombHeldBy.find(net) : sBombHeldBy.end();
            if (holdIt != sBombHeldBy.end()) {
                auto carrier = Anchor::Instance->clients.find(holdIt->second.clientId);
                if (BombHoldExpired(holdIt->second.sinceMs, NowMs()) || carrier == Anchor::Instance->clients.end() ||
                    carrier->second.player == nullptr || carrier->second.sceneNum != gPlayState->sceneNum) {
                    sBombHeldBy.erase(holdIt);
                } else if (!held) {
                    const Actor& hand = carrier->second.player->actor;
                    actor->world.pos.x = hand.world.pos.x;
                    actor->world.pos.y = hand.world.pos.y + static_cast<float>(CVarGetInteger(CVAR_REMOTE_ANCHOR("Coop.BombHandHeight"), 45));
                    actor->world.pos.z = hand.world.pos.z;
                    actor->speedXZ = 0.0f;
                    actor->velocity.y = 0.0f;
                }
            }

            const BombEvent event = BombObserve(tracked, held, timer);
            if (event == BombEvent::Grabbed) {
                if (net == 0) {
                    net = NewBombNetId(); // a bomb Link has just taken out: the partners get their copy now
                    nextNet[actor] = net;
                }
                SendBomb(actor, timer, net, 2); // their copies follow our hand (and blow up there if the fuse ends)
                tracked.announced = true;
            } else if (event == BombEvent::Released) {
                if (net == 0) {
                    net = NewBombNetId();
                    nextNet[actor] = net;
                }
                SendBomb(actor, timer, net, tracked.announced ? 1 : 0);
                tracked.announced = true;
            }
            next[actor] = tracked;
        } else if (actor->id == ACTOR_EN_BOM_CHU) {
            BombTrack tracked;
            auto it = sBombs.find(actor);
            if (it != sBombs.end()) {
                tracked = it->second;
            } else if (net == 0 && !inBowlingAlley && player != nullptr && actor->init == nullptr &&
                       Math_Vec3f_DistXZ(&actor->world.pos, &player->actor.world.pos) < 120.0f) {
                // first time we see it, next to our Link: he just launched it
                net = NewBombNetId();
                nextNet[actor] = net;
                SendBomb(actor, 0, net, 0);
            }
            tracked.announced = true;
            next[actor] = tracked;
        }
    }

    sBombs.swap(next);
    sBombNet.swap(nextNet);
}

const ObjectNews* LatestNews(int32_t kind, int32_t ix, int32_t iy, int32_t iz, int32_t index) {
    return sObjectNews.Latest(kind, gPlayState->sceneNum, ix, iy, iz, index);
}

// Push blocks: a block that stopped somewhere new is announced (its final place, not the push); news from a partner is
// applied when the block is at rest here. Movement itself is not replayed: the block just ends up where it was left.
void TickPushBlocks() {
    std::map<Actor*, TrackedBlock> next;
    for (Actor* actor = gPlayState->actorCtx.actorLists[ACTORCAT_PROP].head; actor != nullptr; actor = actor->next) {
        if (actor->id != ACTOR_OBJ_OSHIHIKI || actor->update == nullptr || actor->init != nullptr) {
            continue;
        }
        ObjOshihiki* block = reinterpret_cast<ObjOshihiki*>(actor);
        const int32_t curX = static_cast<int32_t>(std::lround(actor->world.pos.x));
        const int32_t curY = static_cast<int32_t>(std::lround(actor->world.pos.y));
        const int32_t curZ = static_cast<int32_t>(std::lround(actor->world.pos.z));

        TrackedBlock tracked;
        auto it = sBlocks.find(actor);
        if (it != sBlocks.end()) {
            tracked = it->second;
        } else {
            tracked.index = GetActorListIndex(actor);
            tracked.ix = static_cast<int32_t>(std::lround(actor->home.pos.x));
            tracked.iy = static_cast<int32_t>(std::lround(actor->home.pos.y));
            tracked.iz = static_cast<int32_t>(std::lround(actor->home.pos.z));
            tracked.lastX = curX;
            tracked.lastY = curY;
            tracked.lastZ = curZ;
        }

        const bool moving = (block->stateFlags & (PUSHBLOCK_PUSH | PUSHBLOCK_SETUP_PUSH | PUSHBLOCK_FALL |
                                                  PUSHBLOCK_SETUP_FALL | PUSHBLOCK_MOVE_UNDER)) != 0;
        if (!moving) {
            const ObjectNews* news = LatestNews(0, tracked.ix, tracked.iy, tracked.iz, tracked.index);
            if (news != nullptr && news->seq > tracked.appliedSeq) {
                tracked.appliedSeq = news->seq;
                if (std::abs(news->a - curX) > kBlockMoveEpsilon || std::abs(news->b - curY) > kBlockMoveEpsilon ||
                    std::abs(news->c - curZ) > kBlockMoveEpsilon) {
                    actor->world.pos.x = static_cast<float>(news->a);
                    actor->world.pos.y = static_cast<float>(news->b);
                    actor->world.pos.z = static_cast<float>(news->c);
                    actor->prevPos = actor->world.pos;
                    actor->home.pos.x = actor->world.pos.x;
                    actor->home.pos.z = actor->world.pos.z;
                    tracked.lastX = news->a;
                    tracked.lastY = news->b;
                    tracked.lastZ = news->c;
                    CoopLog("push block (%d,%d,%d) moved to (%d,%d,%d) like the partner left it", tracked.ix,
                            tracked.iy, tracked.iz, news->a, news->b, news->c);
                }
            } else if (std::abs(curX - tracked.lastX) > kBlockMoveEpsilon ||
                       std::abs(curY - tracked.lastY) > kBlockMoveEpsilon ||
                       std::abs(curZ - tracked.lastZ) > kBlockMoveEpsilon) {
                tracked.lastX = curX;
                tracked.lastY = curY;
                tracked.lastZ = curZ;
                Anchor::Instance->SendPacket_WorldObject(0, gPlayState->sceneNum, gPlayState->roomCtx.curRoom.num,
                                                         actor->id, tracked.index, tracked.ix, tracked.iy, tracked.iz,
                                                         curX, curY, curZ);
                sStats.objectsOut++;
                CoopLog("sent push block (%d,%d,%d) now at (%d,%d,%d)", tracked.ix, tracked.iy, tracked.iz, curX,
                        curY, curZ);
            }
        }
        next[actor] = tracked;
    }
    sBlocks.swap(next);
}

// Torches: lighting one (fire arrow, stick, spell...) lights it for the partners too, with the time it has left.
void TickTorches() {
    std::map<Actor*, TrackedTorch> next;
    const int64_t nowMs = NowMs();
    for (Actor* actor = gPlayState->actorCtx.actorLists[ACTORCAT_PROP].head; actor != nullptr; actor = actor->next) {
        if (actor->id != ACTOR_OBJ_SYOKUDAI || actor->update == nullptr || actor->init != nullptr) {
            continue;
        }
        ObjSyokudai* torch = reinterpret_cast<ObjSyokudai*>(actor);

        TrackedTorch tracked;
        auto it = sTorches.find(actor);
        if (it != sTorches.end()) {
            tracked = it->second;
        } else {
            tracked.index = GetActorListIndex(actor);
            tracked.ix = static_cast<int32_t>(std::lround(actor->home.pos.x));
            tracked.iy = static_cast<int32_t>(std::lround(actor->home.pos.y));
            tracked.iz = static_cast<int32_t>(std::lround(actor->home.pos.z));
            tracked.lastTimer = torch->litTimer; // as it is born (lit for good by a flag, or dark)
        }

        const ObjectNews* news = LatestNews(1, tracked.ix, tracked.iy, tracked.iz, tracked.index);
        if (news != nullptr && news->seq > tracked.appliedSeq) {
            tracked.appliedSeq = news->seq;
            if (torch->litTimer == 0) {
                const int32_t timer = TorchTimerAfterDelay(news->a, nowMs - news->sinceMs);
                if (timer != 0) {
                    torch->litTimer = static_cast<int16_t>(timer);
                    CoopLog("torch (%d,%d,%d) lit like the partner's (timer %d)", tracked.ix, tracked.iy, tracked.iz,
                            static_cast<int>(timer));
                }
            }
        } else if (tracked.lastTimer == 0 && torch->litTimer != 0) {
            Anchor::Instance->SendPacket_WorldObject(1, gPlayState->sceneNum, gPlayState->roomCtx.curRoom.num, actor->id,
                                                     tracked.index, tracked.ix, tracked.iy, tracked.iz,
                                                     torch->litTimer, 0, 0);
            sStats.objectsOut++;
            CoopLog("sent torch (%d,%d,%d) lit (timer %d)", tracked.ix, tracked.iy, tracked.iz,
                    static_cast<int>(torch->litTimer));
        }
        tracked.lastTimer = torch->litTimer;
        next[actor] = tracked;
    }
    sTorches.swap(next);
}

int WebState(const BgYdanSp* web) {
    if (web->actionFunc == BgYdanSp_FloorWebBreaking) {
        return 1;
    }
    if (web->actionFunc == BgYdanSp_BurnFloorWeb || web->actionFunc == BgYdanSp_BurnWallWeb) {
        return 2;
    }
    return 0;
}

// Spider webs: the game's own animation is replayed, not just its result. When a partner's floor web starts to stretch
// (somebody jumped on it from high) ours enters the same phase with the same numbers (stretches for 40 updates, tears,
// raises the same flag and plays the same chimes); when one starts to burn, ours burns from the same spot. Without this
// the flag alone makes our web burn away (the shortcut of the Anchor hook), which is not what the original shows.
void TickWebs() {
    std::map<Actor*, TrackedWeb> next;
    for (Actor* actor = gPlayState->actorCtx.actorLists[ACTORCAT_BG].head; actor != nullptr; actor = actor->next) {
        if (actor->id != ACTOR_BG_YDAN_SP || actor->update == nullptr || actor->init != nullptr) {
            continue;
        }
        BgYdanSp* web = reinterpret_cast<BgYdanSp*>(actor);

        TrackedWeb tracked;
        auto it = sWebs.find(actor);
        if (it != sWebs.end()) {
            tracked = it->second;
        } else {
            tracked.index = GetActorListIndex(actor);
            tracked.ix = static_cast<int32_t>(std::lround(actor->home.pos.x));
            tracked.iy = static_cast<int32_t>(std::lround(actor->home.pos.y));
            tracked.iz = static_cast<int32_t>(std::lround(actor->home.pos.z));
            tracked.state = WebState(web); // as it is born (a web that is already going: nothing to announce)
            CoopLog("web seen: home=(%d,%d,%d) idx=%d %s flag=0x%X", tracked.ix, tracked.iy, tracked.iz, tracked.index,
                    web->dyna.actor.params == 0 ? "floor" : "wall", web->isDestroyedSwitchFlag);
        }

        int state = WebState(web);
        if (state == 0) {
            const ObjectNews* stretch = LatestNews(2, tracked.ix, tracked.iy, tracked.iz, tracked.index);
            if (stretch != nullptr && stretch->seq > tracked.appliedStretch) {
                tracked.appliedStretch = stretch->seq;
                if (web->actionFunc == BgYdanSp_FloorWebIdle) {
                    // exactly the numbers of the jump (BgYdanSp_FloorWebIdle)
                    web->unk_16C = 200.0f;
                    web->dyna.actor.room = -1;
                    web->dyna.actor.flags |= ACTOR_FLAG_UPDATE_CULLING_DISABLED;
                    web->timer = 40;
                    Audio_PlayActorSound2(&web->dyna.actor, NA_SE_EV_WEB_BROKEN);
                    web->actionFunc = BgYdanSp_FloorWebBreaking;
                    tracked.state = 1; // our own copy of it: nothing to announce
                    CoopLog("web (%d,%d,%d) stretching like the partner's", tracked.ix, tracked.iy, tracked.iz);
                }
            }
            const ObjectNews* burn = LatestNews(3, tracked.ix, tracked.iy, tracked.iz, tracked.index);
            if (burn != nullptr && burn->seq > tracked.appliedBurn) {
                tracked.appliedBurn = burn->seq;
                if (web->actionFunc == BgYdanSp_FloorWebIdle || web->actionFunc == BgYdanSp_WallWebIdle) {
                    web->dyna.actor.home.pos.x = static_cast<float>(burn->a);
                    web->dyna.actor.home.pos.y = static_cast<float>(burn->b);
                    web->dyna.actor.home.pos.z = static_cast<float>(burn->c);
                    BgYdanSp_BurnWeb(web, gPlayState);
                    tracked.state = 2;
                    CoopLog("web (%d,%d,%d) burning like the partner's", tracked.ix, tracked.iy, tracked.iz);
                }
            }
        } else if (state == 2 && tracked.state == 2 && web->timer >= 26) {
            // burning because the flag arrived first: take the place where the fire started from the partner's news
            const ObjectNews* burn = LatestNews(3, tracked.ix, tracked.iy, tracked.iz, tracked.index);
            if (burn != nullptr && burn->seq > tracked.appliedBurn) {
                tracked.appliedBurn = burn->seq;
                web->dyna.actor.home.pos.x = static_cast<float>(burn->a);
                web->dyna.actor.home.pos.y = static_cast<float>(burn->b);
                web->dyna.actor.home.pos.z = static_cast<float>(burn->c);
            }
        }

        if (state == 0 && tracked.state != 0) {
            state = tracked.state; // we have just put it in that phase ourselves for the partner: not ours to announce
        }
        if (state != tracked.state) {
            // our own Link did it (or the flag made it burn): tell the partners, with the game's own numbers
            if (state == 1) {
                Anchor::Instance->SendPacket_WorldObject(2, gPlayState->sceneNum, gPlayState->roomCtx.curRoom.num,
                                                         actor->id, tracked.index, tracked.ix, tracked.iy, tracked.iz,
                                                         0, 0, 0);
                sStats.objectsOut++;
                CoopLog("sent web (%d,%d,%d) stretching", tracked.ix, tracked.iy, tracked.iz);
            } else if (state == 2 && tracked.state == 0) {
                Anchor::Instance->SendPacket_WorldObject(
                    3, gPlayState->sceneNum, gPlayState->roomCtx.curRoom.num, actor->id, tracked.index, tracked.ix,
                    tracked.iy, tracked.iz, static_cast<int32_t>(std::lround(actor->home.pos.x)),
                    static_cast<int32_t>(std::lround(actor->home.pos.y)),
                    static_cast<int32_t>(std::lround(actor->home.pos.z)));
                sStats.objectsOut++;
                CoopLog("sent web (%d,%d,%d) burning", tracked.ix, tracked.iy, tracked.iz);
            }
            tracked.state = state;
        }
        next[actor] = tracked;
    }
    sWebs.swap(next);
}

int LiftState(const ObjLift* lift) {
    if (lift->actionFunc == ObjLift_Shake) {
        return 1;
    }
    if (lift->actionFunc == ObjLift_Fall) {
        return 2;
    }
    return 0;
}

// Collapsing platforms: stepping on one starts its shake and fall for us only; the partner's copy would stay solid until he
// reloads the room (the game only looks at the flag when the platform is born). Same recipe as the web: when ours begins
// to shake / fall the partners are told, and theirs goes through the same phases (shake 20 frames, fall, fragments, flag).
void TickLifts() {
    std::map<Actor*, TrackedLift> next;
    for (Actor* actor = gPlayState->actorCtx.actorLists[ACTORCAT_BG].head; actor != nullptr; actor = actor->next) {
        if (actor->id != ACTOR_OBJ_LIFT || actor->update == nullptr || actor->init != nullptr) {
            continue;
        }
        ObjLift* lift = reinterpret_cast<ObjLift*>(actor);
        TrackedLift tracked;
        auto it = sLifts.find(actor);
        if (it != sLifts.end()) {
            tracked = it->second;
        } else {
            tracked.index = GetActorListIndex(actor);
            tracked.ix = static_cast<int32_t>(std::lround(actor->home.pos.x));
            tracked.iy = static_cast<int32_t>(std::lround(actor->home.pos.y));
            tracked.iz = static_cast<int32_t>(std::lround(actor->home.pos.z));
            tracked.state = LiftState(lift);
            CoopLog("platform seen: home=(%d,%d,%d) idx=%d", tracked.ix, tracked.iy, tracked.iz, tracked.index);
        }
        int state = LiftState(lift);
        if (state == 0 && lift->actionFunc == ObjLift_Wait) {
            const ObjectNews* news = LatestNews(4, tracked.ix, tracked.iy, tracked.iz, tracked.index);
            if (news != nullptr && news->seq > tracked.appliedSeq) {
                tracked.appliedSeq = news->seq;
                if (news->a == 2) {
                    ObjLift_SetupFall(lift);
                    tracked.state = 2;
                } else {
                    ObjLift_SetupShake(lift);
                    tracked.state = 1;
                }
                CoopLog("platform (%d,%d,%d) collapsing like the partner's", tracked.ix, tracked.iy, tracked.iz);
            }
        }
        if (state == 0 && tracked.state != 0) {
            state = tracked.state; // put there by the partner's news just now
        }
        if (state != tracked.state) {
            if (tracked.state == 0 && state != 0) {
                Anchor::Instance->SendPacket_WorldObject(4, gPlayState->sceneNum, gPlayState->roomCtx.curRoom.num,
                                                         actor->id, tracked.index, tracked.ix, tracked.iy, tracked.iz,
                                                         state, 0, 0);
                sStats.objectsOut++;
                CoopLog("sent platform (%d,%d,%d) collapsing (%d)", tracked.ix, tracked.iy, tracked.iz, state);
            }
            tracked.state = state;
        }
        next[actor] = tracked;
    }
    sLifts.swap(next);
}

// What counts as a mechanism: background (dyna) actors and a few props, except the ones that must stay local on
// purpose (water level, the Forest Temple elevator) and doors (opened by whoever walks through).
bool IsMotionCandidate(const Actor* actor) {
    switch (actor->id) {
        case ACTOR_BG_MIZU_WATER: // the water plane follows the (shared) water level flags by itself
        case ACTOR_BG_HAKA_WATER:
        case ACTOR_DOOR_SHUTTER:
        case ACTOR_EN_DOOR:
        case ACTOR_DOOR_KILLER:
        case ACTOR_DOOR_ANA:
        case ACTOR_BG_TOKI_SWD:
        case ACTOR_BG_HEAVY_BLOCK:
            return false;
        case ACTOR_BG_HIDAN_FWBIG:
        case ACTOR_BG_HAKA_SGAMI:
        case ACTOR_BG_YDAN_MARUTA:
            return true;
        default:
            return actor->category == ACTORCAT_BG;
    }
}

bool Differs(const Vec3s& a, const Vec3s& b) {
    return a.x != b.x || a.y != b.y || a.z != b.z;
}

// Who decides where a mechanism is: the player standing on it (he is using it), otherwise the owner of the room. Everybody
// else is pulled to that place and kept at the same point of its cycle.
void TickMotion() {
    static uint32_t sLastMotionOwner = 0;
    if (sOwnerId != sLastMotionOwner) {
        // Another device owns the room now (the old owner left, or a newcomer took part): what the old one said is stale.
        // This device's own mechanisms carry on from where they were, and the news of the new owner starts afresh.
        sLastMotionOwner = sOwnerId;
        sMotionNews.clear();
    }
    const int64_t frame = static_cast<int64_t>(gPlayState->gameplayFrames);
    // Ganon's tower collapse is on a timer per player and stays local; nothing is pulled while a cutscene runs here.
    sPhaseBudget = kPhaseBudgetPerFrame;
    if (MotionSceneIsLocal(gPlayState->sceneNum, SCENE_GANONS_TOWER_COLLAPSE_EXTERIOR,
                           SCENE_GANONS_TOWER_COLLAPSE_INTERIOR)) {
        sMotion.clear();
        return;
    }
    const bool owner = sWasOwner && !sPuppetRoom;
    const bool pullAllowed = SyncPositionsEnabled() && gPlayState->csCtx.state == CS_STATE_IDLE;
    const bool follower = sPuppetRoom && pullAllowed;
    const uint32_t myId = Anchor::Instance->ownClientId;
    nlohmann::json entries = nlohmann::json::array();
    bool anyClaim = false;
    std::map<Actor*, MotionTrack> next;

    // The mechanism our Link is standing on (a lift, an elevator, a platform that goes down with weight)
    Actor* standingOn = nullptr;
    {
        Player* me = GET_PLAYER(gPlayState);
        if (me != nullptr && (me->actor.bgCheckFlags & BGCHECKFLAG_GROUND) && me->actor.floorBgId != BGCHECK_SCENE) {
            DynaPolyActor* dyna = DynaPoly_GetActor(&gPlayState->colCtx, me->actor.floorBgId);
            if (dyna != nullptr) {
                standingOn = &dyna->actor;
            }
        }
    }

    const int categories[2] = { ACTORCAT_BG, ACTORCAT_PROP };
    for (int category : categories) {
        for (Actor* actor = gPlayState->actorCtx.actorLists[category].head; actor != nullptr; actor = actor->next) {
            if (actor->update == nullptr || actor->init != nullptr || !IsMotionCandidate(actor)) {
                continue;
            }
            MotionTrack track;
            auto it = sMotion.find(actor);
            if (it != sMotion.end()) {
                track = it->second;
                if (std::fabs(actor->world.pos.x - track.prevPos.x) > 0.01f ||
                    std::fabs(actor->world.pos.y - track.prevPos.y) > 0.01f ||
                    std::fabs(actor->world.pos.z - track.prevPos.z) > 0.01f || Differs(actor->world.rot, track.prevRot) ||
                    Differs(actor->shape.rot, track.prevShape)) {
                    if (track.movedFrame <= -1000 && sMotionLogged < 40) {
                        sMotionLogged++;
                        CoopLog("mechanism moving: actor=0x%X idx=%d spawn=(%d,%d,%d) now=(%.0f,%.0f,%.0f)", actor->id,
                                track.index, track.ix, track.iy, track.iz, actor->world.pos.x, actor->world.pos.y,
                                actor->world.pos.z);
                    }
                    track.movedFrame = frame;
                    // A mechanism that moves keeps updating even when far from the camera, so its phase is the same on
                    // every device whether somebody is looking at it or not
                    actor->flags |= ACTOR_FLAG_UPDATE_CULLING_DISABLED;
                }
            } else {
                track.index = GetActorListIndex(actor);
                track.ix = static_cast<int32_t>(std::lround(actor->home.pos.x));
                track.iy = static_cast<int32_t>(std::lround(actor->home.pos.y));
                track.iz = static_cast<int32_t>(std::lround(actor->home.pos.z));
            }

            // Who leads this mechanism now: our Link if he stands on one that moves (unless a partner with a lower id also
            // does), a partner standing on it, or the owner of the room
            const bool iAmOnIt = actor == standingOn && track.movedFrame > -1000;
            auto newsIt = sMotionNews.find({ actor->id, track.index, track.ix, track.iy, track.iz });
            bool useNews = false;
            if (newsIt != sMotionNews.end() && pullAllowed) {
                const MotionNews& n = newsIt->second;
                const bool claimFresh = n.claim && (frame - n.frame) <= kMotionClaimHold;
                if (claimFresh) {
                    useNews = !iAmOnIt || ClaimWins(n.from, myId);
                } else {
                    useNews = follower && !iAmOnIt;
                }
            }
            const bool leading = iAmOnIt && !useNews;

            if (useNews && newsIt->second.frame > track.appliedFrame) {
                const MotionNews& n = newsIt->second;
                track.appliedFrame = n.frame;
                const float dx = n.x - actor->world.pos.x;
                const float dy = n.y - actor->world.pos.y;
                const float dz = n.z - actor->world.pos.z;
                const float drift = std::sqrt(dx * dx + dy * dy + dz * dz);
                const bool rotOff = actor->world.rot.x != n.rot[0] || actor->world.rot.y != n.rot[1] ||
                                    actor->world.rot.z != n.rot[2] || actor->shape.rot.x != n.shape[0] ||
                                    actor->shape.rot.y != n.shape[1] || actor->shape.rot.z != n.shape[2];
                if (drift > kMotionSnapEpsilon || rotOff) {
                    actor->world.pos.x = n.x;
                    actor->world.pos.y = n.y;
                    actor->world.pos.z = n.z;
                    actor->world.rot.x = n.rot[0];
                    actor->world.rot.y = n.rot[1];
                    actor->world.rot.z = n.rot[2];
                    actor->shape.rot.x = n.shape[0];
                    actor->shape.rot.y = n.shape[1];
                    actor->shape.rot.z = n.shape[2];
                    sStats.motionSnaps++;
                    if (drift > 12.0f) {
                        sStats.motionBigSnaps++;
                    }
                    track.movedFrame = frame; // we moved it: it counts as moving for the next frame's comparison
                }
                // Same point of its cycle as the leader's copy: run the updates we are missing, or hold back
                if (n.active && PhaseLockEnabled()) {
                    const PhasePlan plan = PlanPhase(n.age, track.age);
                    track.extra = plan.extra;
                    track.skip = plan.skip;
                    if (plan.extra != 0 || plan.skip != 0) {
                        sStats.motionPhaseFixes++;
                    }
                } else {
                    track.extra = 0;
                    track.skip = 0;
                }
            } else if (!useNews && (leading || (owner && SendMechanism(frame, track.movedFrame, kMotionActiveFrames,
                                                                      sMotionPackets, kMotionIdleEvery))) &&
                       entries.size() < kMaxMotionEntries) {
                if (leading) {
                    anyClaim = true;
                    track.extra = 0;
                    track.skip = 0;
                }
                entries.push_back(nlohmann::json::array(
                    { actor->id, track.ix, track.iy, track.iz, Json::Round1(actor->world.pos.x),
                      Json::Round1(actor->world.pos.y), Json::Round1(actor->world.pos.z), actor->world.rot.x,
                      actor->world.rot.y, actor->world.rot.z, actor->shape.rot.x, actor->shape.rot.y, actor->shape.rot.z,
                      track.index, track.age, (leading || frame - track.movedFrame <= kMotionActiveFrames) ? 1 : 0,
                      leading ? 1 : 0 }));
            }

            track.prevPos = actor->world.pos;
            track.prevRot = actor->world.rot;
            track.prevShape = actor->shape.rot;
            next[actor] = track;
        }
    }
    sMotion.swap(next);

    if (!entries.empty() && (owner || anyClaim) && (++sMotionTick % kMotionSendEveryFrames) == 0) {
        Anchor::Instance->SendPacket_WorldMotion(gPlayState->sceneNum, gPlayState->roomCtx.curRoom.num, entries);
        sStats.motionSent++;
        sMotionPackets++;
    }
}

// A guest that loaded its save before the host loaded its own got a stale world (or none): when the host's save becomes
// loaded, ask for the host's world again. (The request made when the guest itself loaded is not repeated.)
void TickHostWorld() {
    if (sSkippedNotice.exchange(false)) {
        Notification::Emit({ .message = "Guest session: your save file was not changed (Network > Anchor > Keep This World "
                                        "in My Save, if you want to keep it)" });
    }
    static bool sPrimed = false;
    static bool sHostLoadedBefore = false;
    Anchor* anchor = Anchor::Instance;
    if (anchor == nullptr || !anchor->isConnected || !anchor->IsSaveLoaded() || !anchor->IsWorldGuest()) {
        sPrimed = false;
        sHostLoadedBefore = false;
        return;
    }
    bool hostLoaded = false;
    for (const auto& [id, client] : anchor->clients) {
        if (!client.self && client.online && client.isWorldHost && client.isSaveLoaded) {
            hostLoaded = true;
        }
    }
    if (sPrimed && hostLoaded && !sHostLoadedBefore) {
        CoopLog("the host just loaded its save: asking for its world");
        anchor->SendPacket_RequestTeamState();
    }
    sPrimed = true;
    sHostLoadedBefore = hostLoaded;
}

// Boss phases (for now only measured, nothing is forced): the owner of the room tells the phase of each boss when it changes
// and every 2 s; our copy compares and logs how long it stays in another phase. This is the data that tells which bosses
// and which phases really diverge, before anything is corrected.
void TickBossPhase() {
    const bool owner = sWasOwner && !sPuppetRoom;
    const bool follower = sPuppetRoom;
    const int64_t frame = static_cast<int64_t>(gPlayState->gameplayFrames);
    std::map<Actor*, BossTrack> next;
    for (Actor* actor = gPlayState->actorCtx.actorLists[ACTORCAT_BOSS].head; actor != nullptr; actor = actor->next) {
        const int index = GetActorListIndex(actor);
        if (actor->update == nullptr || actor->init != nullptr || index < 0) {
            continue;
        }
        const int action = BossActionIndex(actor);
        if (action < 0) {
            continue;
        }
        BossTrack track;
        auto it = sBossTracks.find(actor);
        if (it != sBossTracks.end()) {
            track = it->second;
        }
        const bool phaseChanged = track.lastSeen != action;
        if (phaseChanged) {
            track.lastSeen = action;
            CoopLog("boss %s phase -> %s (#%d)", KeyLabel(MakeKey(actor)).c_str(), BossActionName(actor->id, action),
                    action);
        }
        if (owner) {
            if (action != track.lastSent || frame - track.lastSendFrame >= kBossBeaconEveryFrames) {
                int extraTimer = -1;
                int extraAnim = -1;
                if (actor->id == ACTOR_BOSS_GOMA) {
                    BossGoma_CoopPhaseExtra(reinterpret_cast<BossGoma*>(actor), &extraTimer, &extraAnim);
                }
                Anchor::Instance->SendPacket_BossPhase(gPlayState->sceneNum, gPlayState->roomCtx.curRoom.num, actor->id,
                                                       index, action, actor->colChkInfo.health, extraTimer, extraAnim);
                sStats.bossPhaseSent++;
                track.lastSent = action;
                track.lastSendFrame = frame;
            }
        } else if (follower) {
            auto news = sBossNews.find({ actor->id, index });
            if (news != sBossNews.end() && frame - news->second.frame <= kBossBeaconEveryFrames * 3) {
                const int64_t now = NowMs();
                if (news->second.action != action) {
                    if (track.outOfStepSinceMs == 0 || phaseChanged) {
                        // our copy moved on by itself: only a copy that stays in one wrong phase is "stuck"
                        track.outOfStepSinceMs = now;
                    } else {
                        const int64_t stuckMs = now - track.outOfStepSinceMs;
                        // Bring our copy to the owner's phase with the game's own setup of that phase (the position
                        // already follows the owner; without this the copy stays in its intro / idle animation).
                        // Gohma: almost at once (kBossForceMs, about 5 frames: enough to ignore the normal frame or two of
                        // difference between the devices) and with its own function (it also closes the intro and creates
                        // the room's slab). Every other boss: the generated one, a little more patiently, and never into or
                        // out of a phase that is a cutscene / intro / death each device runs by itself.
                        const bool isGoma = actor->id == ACTOR_BOSS_GOMA;
                        const bool neighbors = isGoma && GomaPhasesAreNeighbors(action, news->second.action);
                        const int64_t waitMs = isGoma ? (neighbors ? kBossForceNeighborMs : kBossForceMs)
                                                      : kBossForceOtherMs;
                        bool forced = false;
                        if (BossPhaseMatchEnabled() && stuckMs >= waitMs &&
                            now - track.lastForceMs >= kBossForceCooldownMs) {
                            if (isGoma) {
                                forced = BossGoma_CoopForcePhase(reinterpret_cast<BossGoma*>(actor), gPlayState,
                                                                 news->second.action, news->second.timer,
                                                                 news->second.anim) != 0;
                            } else if (!BossPhaseIsLocalOnly(actor->id, action) &&
                                       !BossPhaseIsLocalOnly(actor->id, news->second.action)) {
                                forced = BossForcePhaseGeneric(actor, gPlayState, news->second.action);
                            }
                        }
                        if (forced) {
                            CoopLog("boss %s: our copy was in %s for %d ms: forced into the owner's phase (%s)",
                                    KeyLabel(MakeKey(actor)).c_str(), BossActionName(actor->id, action),
                                    static_cast<int>(stuckMs), BossActionName(actor->id, news->second.action));
                            sStats.bossPhaseForced++;
                            track.lastForceMs = now;
                            track.lastSeen = -2; // the next check logs the new phase
                            track.outOfStepSinceMs = now;
                            track.outOfStepLogged = false;
                        } else if (stuckMs >= kBossOutOfStepMs && !track.outOfStepLogged) {
                            track.outOfStepLogged = true;
                            sStats.bossPhaseOutOfStep++;
                            CoopLog("boss %s: our copy is in %s, the owner's in %s (for %d ms)",
                                    KeyLabel(MakeKey(actor)).c_str(), BossActionName(actor->id, action),
                                    BossActionName(actor->id, news->second.action), static_cast<int>(stuckMs));
                        }
                    }
                } else {
                    if (track.outOfStepLogged) {
                        CoopLog("boss %s: our copy is back in step with the owner's (%s)", KeyLabel(MakeKey(actor)).c_str(),
                                BossActionName(actor->id, action));
                    }
                    track.outOfStepSinceMs = 0;
                    track.outOfStepLogged = false;
                }
            }
        }
        next[actor] = track;
    }
    sBossTracks.swap(next);
}

// MARK: - Animation probe (developer tool, off by default: Coop.Probe)
// Writes to the co-op log what every piece of scenery does: "moved" (an episode of movement: for how many frames, how far)
// and "gone" (it disappeared: after how long it moved, how far, and whether a partner's event had just arrived). The same
// lines on two devices (the one that did the thing and the one that was told) are compared by tools/compare_probe.py:
// a difference is an animation that was not carried over (a "pop", a shortcut, a missing phase).
struct ProbeActor {
    int32_t id = 0, index = -1;
    int32_t hx = 0, hy = 0, hz = 0;
    int64_t first = 0;
    Vec3f last = { 0, 0, 0 }, start = { 0, 0, 0 };
    Vec3s lastRot = { 0, 0, 0 };
    bool moving = false;
    int moveFrames = 0, idle = 0, episodes = 0;
    float maxDisp = 0;
    int64_t causeAtStart = -1;
    bool wasDying = false;
};
std::map<Actor*, ProbeActor> sProbeActors;
std::atomic<int64_t> sLastRemoteFrame{ -100000 };
std::string sLastRemoteWhat;
int sProbeScene = -1, sProbeRoom = -1, sProbeLines = 0;
int64_t sProbeRoomChangeFrame = 0;

bool ProbeEnabled() {
    return CVarGetInteger(CVAR_REMOTE_ANCHOR("Coop.Probe"), 0) != 0;
}

bool ProbeCategory(const Actor* actor) {
    if (actor->draw == nullptr) {
        return false; // invisible triggers (message / cutscene tags): vanishing without an animation is their normal
    }
    switch (actor->category) {
        case ACTORCAT_BG:
        case ACTORCAT_PROP:
        case ACTORCAT_SWITCH:
        case ACTORCAT_DOOR:
        case ACTORCAT_CHEST:
        case ACTORCAT_ITEMACTION:
            return true;
        default:
            return false;
    }
}

// "remote:37" = a partner's event arrived 37 frames before; "local" = nothing came from outside lately
std::string ProbeCause(int64_t frame, int64_t sinceFrame) {
    const int64_t ago = sinceFrame - sLastRemoteFrame.load();
    if (sLastRemoteFrame.load() < 0 || ago < 0 || ago > 150) {
        return "local";
    }
    return "remote:" + std::to_string(ago);
}

void ProbeLog(const char* what, const ProbeActor& p, int64_t frame, const std::string& cause, float disp, int frames) {
    if (sProbeLines >= 600) {
        return; // no flood: a room full of spinning things
    }
    sProbeLines++;
    std::string name = "?";
    try {
        if (ActorDB::Instance != nullptr && p.id >= 0 && p.id < ActorDB::Instance->GetEntryCount()) {
            name = ActorDB::Instance->RetrieveEntry(p.id).name;
        }
    } catch (...) {
    }
    CoopLog("probe: %s scene=%d id=0x%X idx=%d home=(%d,%d,%d) life=%d moved=%d disp=%d cause=%s (%s)", what,
            gPlayState->sceneNum, p.id, p.index, p.hx, p.hy, p.hz, static_cast<int>(frame - p.first), frames,
            static_cast<int>(disp), cause.c_str(), name.c_str());
}

void TickProbe() {
    // (no save loaded = the title screen's demo scene: its trees "disappearing" is only noise)
    if (!ProbeEnabled() || gPlayState == nullptr || Anchor::Instance == nullptr || !Anchor::Instance->IsSaveLoaded()) {
        sProbeActors.clear();
        return;
    }
    const int64_t frame = static_cast<int64_t>(gPlayState->gameplayFrames);
    if (sProbeScene != gPlayState->sceneNum || sProbeRoom != gPlayState->roomCtx.curRoom.num) {
        if (sProbeScene != gPlayState->sceneNum) {
            sProbeLines = 0;
        }
        sProbeScene = gPlayState->sceneNum;
        sProbeRoom = gPlayState->roomCtx.curRoom.num;
        sProbeRoomChangeFrame = frame;
        sProbeActors.clear(); // a room change takes its actors away: nothing "disappeared" by itself
        return;
    }
    if (frame - sProbeRoomChangeFrame < 30 || gPlayState->transitionTrigger != TRANS_TRIGGER_OFF) {
        return;
    }

    std::map<Actor*, ProbeActor> next;
    for (int cat = 0; cat < ACTORCAT_MAX; cat++) {
        for (Actor* actor = gPlayState->actorCtx.actorLists[cat].head; actor != nullptr; actor = actor->next) {
            if (!ProbeCategory(actor) || actor->init != nullptr) {
                continue;
            }
            const bool dying = actor->update == nullptr;
            ProbeActor p;
            auto it = sProbeActors.find(actor);
            if (it != sProbeActors.end()) {
                p = it->second;
            } else {
                p.id = actor->id;
                p.index = GetActorListIndex(actor);
                p.hx = static_cast<int32_t>(std::lround(actor->home.pos.x));
                p.hy = static_cast<int32_t>(std::lround(actor->home.pos.y));
                p.hz = static_cast<int32_t>(std::lround(actor->home.pos.z));
                p.first = frame;
                p.last = actor->world.pos;
                p.lastRot = actor->shape.rot;
            }
            const float step = Math_Vec3f_DistXYZ(&actor->world.pos, &p.last);
            const int rotStep = std::abs(actor->shape.rot.x - p.lastRot.x) + std::abs(actor->shape.rot.y - p.lastRot.y) +
                                std::abs(actor->shape.rot.z - p.lastRot.z);
            if (step > 0.5f || rotStep > 64) {
                if (!p.moving) {
                    p.moving = true;
                    p.start = p.last;
                    p.moveFrames = 0;
                    p.maxDisp = 0;
                    p.idle = 0;
                    p.causeAtStart = sLastRemoteFrame.load();
                }
                p.moveFrames++;
                p.idle = 0;
                p.maxDisp = std::max(p.maxDisp, Math_Vec3f_DistXYZ(&actor->world.pos, &p.start));
            } else if (p.moving && ++p.idle >= 15) {
                if (p.moveFrames >= 3 && p.maxDisp >= 3.0f && p.episodes < 3) {
                    p.episodes++;
                    ProbeLog("moved", p, frame, ProbeCause(frame, p.causeAtStart + 0), p.maxDisp, p.moveFrames);
                }
                p.moving = false;
            }
            p.last = actor->world.pos;
            p.lastRot = actor->shape.rot;
            if (dying && !p.wasDying) {
                p.wasDying = true;
                ProbeLog("gone", p, frame, ProbeCause(frame, frame), p.maxDisp, p.moving ? p.moveFrames : 0);
            }
            next[actor] = p;
        }
    }
    // anything that was here and is not any more (removed without going through Actor_Kill this frame)
    for (const auto& [actor, p] : sProbeActors) {
        if (next.find(actor) == next.end() && !p.wasDying) {
            ProbeLog("gone", p, frame, ProbeCause(frame, frame), p.maxDisp, p.moving ? p.moveFrames : 0);
        }
    }
    sProbeActors.swap(next);
}

void TickWorld() {
    if (!WorldSyncActive()) {
        sSceneryPending.clear();
        sGhostRequests.clear();
        sBombNet.clear();
        sBombs.clear();
        sKusaIntact.clear();
    sKanbanIntact.clear();
    sBombHeldBy.clear();
    sBossNews.clear();
    sBossTracks.clear();
        sBlocks.clear();
        sTorches.clear();
    sWebs.clear();
    sLifts.clear();
        sMotion.clear();
        sMotionNews.clear();
        return;
    }
    sSceneryDead.Expire(NowMs());
    sObjectNews.Expire(NowMs());
    if ((gPlayState->gameplayFrames % 20) == 0) {
        // What the partners broke / moved belongs to its room: when nobody is in the room any more, it starts over (as in
        // the game), so a block or a pot is never "remembered" into a room that has been reset.
        RoomSet occupied;
        occupied.insert({ gPlayState->sceneNum, gPlayState->roomCtx.curRoom.num });
        for (const auto& [id, client] : Anchor::Instance->clients) {
            if (!client.self && client.online && client.isSaveLoaded) {
                occupied.insert({ client.sceneNum, client.curRoomNum });
            }
        }
        sSceneryDead.PurgeUnoccupied(NowMs(), occupied);
        sObjectNews.PurgeUnoccupied(NowMs(), occupied);
    }
    TickGrassStumps();
    TickKanban();
    TickBossPhase();
    TickBombs();
    TickPushBlocks();
    TickTorches();
    TickWebs();
    TickLifts();
    TickMotion();
}

// The kind of hit that breaks this particular object: one its own collider accepts (pots and grass take almost
// anything, hammer rocks only the hammer, signs the sword...). 0 = no collider registered this frame (try again).
uint32_t BreakingDamageFlags(Actor* actor) {
    Collider* collider = FindAcCollider(actor, 0);
    if (collider == nullptr) {
        return 0;
    }
    ColliderInfo* info = SelectElement(collider, 0);
    if (info == nullptr) {
        return 0;
    }
    const uint32_t accepted = info->bumper.dmgFlags;
    const uint32_t preferred[] = { DMG_EXPLOSIVE,     DMG_HAMMER_SWING, DMG_SLASH_MASTER, DMG_SLASH_KOKIRI,
                                   DMG_BOOMERANG,     DMG_ARROW_NORMAL, DMG_DEKU_STICK,   DMG_HAMMER_JUMP };
    for (uint32_t flag : preferred) {
        if (accepted & flag) {
            return flag;
        }
    }
    return accepted & (~accepted + 1); // lowest accepted bit
}

// The element of a collider that was just hit (nullptr if none).
ColliderInfo* HitElement(Collider* collider) {
    switch (collider->shape) {
        case COLSHAPE_JNTSPH: {
            ColliderJntSph* jntSph = (ColliderJntSph*)collider;
            for (int i = 0; jntSph->elements != nullptr && i < jntSph->count; i++) {
                if (jntSph->elements[i].info.bumperFlags & BUMP_HIT) {
                    return &jntSph->elements[i].info;
                }
            }
            return nullptr;
        }
        case COLSHAPE_CYLINDER: {
            ColliderCylinder* cylinder = (ColliderCylinder*)collider;
            return (cylinder->info.bumperFlags & BUMP_HIT) ? &cylinder->info : nullptr;
        }
        case COLSHAPE_TRIS: {
            ColliderTris* tris = (ColliderTris*)collider;
            for (int i = 0; tris->elements != nullptr && i < tris->count; i++) {
                if (tris->elements[i].info.bumperFlags & BUMP_HIT) {
                    return &tris->elements[i].info;
                }
            }
            return nullptr;
        }
        default:
            return nullptr;
    }
}

// Which scenery / background actors our own attacks hit this frame (not the hits we injected for a partner). If one of
// them kills itself in its next update, that is a break. Called in stage 1 of the collision pass.
void CollectHitObjects() {
    sHitObjects.clear();
    if (!WorldSyncActive()) {
        return;
    }
    CollisionCheckContext* ctx = &gPlayState->colChkCtx;
    for (int i = 0; i < ctx->colACCount && sHitObjects.size() < 128; i++) {
        Collider* collider = ctx->colAC[i];
        if (collider == nullptr || collider->actor == nullptr || !(collider->acFlags & AC_HIT) ||
            !IsSceneryId(collider->actor->id)) {
            continue;
        }
        ColliderInfo* info = HitElement(collider);
        if (info == nullptr || info->acHitInfo == nullptr || IsInjectedInfo(info->acHitInfo)) {
            continue;
        }
        sHitObjects[collider->actor] = info->acHitInfo->toucher.dmgFlags;
    }
}

// Called in stage 0 of the collision pass: actors have just been updated, none is being iterated.
void ProcessWorldStage0() {
    if (!WorldSyncActive()) {
        return;
    }

    auto spawnGhost = [](const GhostRequest& req) -> Actor* {
        Actor* spawned =
            Actor_Spawn(&gPlayState->actorCtx, gPlayState, req.actorId, req.x, req.y, req.z, 0, req.rotY, 0, 0);
        if (spawned == nullptr) {
            return nullptr;
        }
        sBombNet[spawned] = req.netId;
        spawned->speedXZ = req.speed;
        spawned->velocity.y = req.velY;
        spawned->world.rot.y = req.rotY;
        spawned->shape.rot.y = req.rotY;
        if (req.actorId == ACTOR_EN_BOM) {
            reinterpret_cast<EnBom*>(spawned)->timer = req.timer;
        }
        sStats.bombsIn++;
        return spawned;
    };

    for (const GhostRequest& req : sGhostRequests) {
        Actor* known = nullptr;
        for (const auto& [bomb, net] : sBombNet) {
            if (net == req.netId && bomb->update != nullptr) {
                known = bomb;
                break;
            }
        }
        if (req.mode == 2) {
            // Both of us grabbed the same bomb before hearing about the other: the lowest client id keeps it
            Player* me = GET_PLAYER(gPlayState);
            if (known != nullptr && me != nullptr && known->parent == &me->actor) {
                sStats.bombDisputes++;
                if (ClaimWins(req.from, Anchor::Instance->ownClientId)) {
                    Player_DetachHeldActor(gPlayState, me); // our Link lets go, as if it were taken from his hands
                    auto track = sBombs.find(known);
                    if (track != sBombs.end()) {
                        track->second.heldByUs = false; // not a throw: nothing to announce
                    }
                    sBombHeldBy[req.netId] = { req.from, NowMs() };
                    CoopLog("bomb #%X: both grabbed it, the partner (lower id) keeps it: ours let go",
                            static_cast<unsigned>(req.netId));
                } else {
                    CoopLog("bomb #%X: both grabbed it, we (lower id) keep it", static_cast<unsigned>(req.netId));
                }
                continue;
            }
            // A partner picked a bomb up: our copy follows his hand until he throws it. A bomb he has just taken out of
            // his bag has no copy here yet: it is created now, in his hand.
            if (known == nullptr) {
                known = spawnGhost(req);
            }
            if (known != nullptr) {
                sBombHeldBy[req.netId] = { req.from, NowMs() };
            }
            continue;
        }
        sBombHeldBy.erase(req.netId); // thrown (or spawned): no longer carried
        if (req.mode == 1) {
            // A partner picked up a bomb (ours, or the copy of somebody else's) and threw it again: our copy of that bomb
            // goes where they threw it. Not while our own Link is carrying it.
            Player* player = GET_PLAYER(gPlayState);
            if (known != nullptr && known->parent == nullptr && (player == nullptr || known->parent != &player->actor) &&
                known->id == req.actorId && known->params == BOMB_BODY) {
                known->world.pos.x = req.x;
                known->world.pos.y = req.y;
                known->world.pos.z = req.z;
                known->speedXZ = req.speed;
                known->velocity.y = req.velY;
                known->world.rot.y = req.rotY;
                known->shape.rot.y = req.rotY;
                reinterpret_cast<EnBom*>(known)->timer = req.timer;
                CoopLog("bomb #%X moved: a partner threw it again", static_cast<unsigned>(req.netId));
            }
            continue;
        }
        if (known != nullptr) {
            continue; // we already have this bomb (the packet came twice)
        }
        spawnGhost(req);
    }
    sGhostRequests.clear();

    for (size_t i = 0; i < sSceneryPending.size();) {
        PendingScenery& pending = sSceneryPending[i];
        Actor* actor = FindSceneryActor(pending.key);
        if (actor == nullptr) {
            sSceneryPending.erase(sSceneryPending.begin() + i); // it broke by itself (or is gone)
            continue;
        }
        if (actor->id == ACTOR_EN_KANBAN && (actor->xzDistToPlayer > kSceneryFarDistance ||
                                             pending.frames >= kSceneryInjectFrames + 5)) {
            sSceneryPending.erase(sSceneryPending.begin() + i); // a sign is never removed: it just was not cut here
            continue;
        }
        if (actor->xzDistToPlayer <= kSceneryFarDistance && pending.frames >= kSceneryInjectFrames + 5) {
            // The same hit did not break our copy: it goes anyway, with the sound of what it was, and is logged so that the
            // kind that needs its own "recipe" shows up
            CoopLog("scenery copy removed without breaking: actor=0x%X (needs a recipe?)", actor->id);
            SoundSource_PlaySfxAtFixedWorldPos(gPlayState, &actor->world.pos, 20, BreakSfxFor(actor->id));
        }
        if (actor->xzDistToPlayer > kSceneryFarDistance || pending.frames >= kSceneryInjectFrames + 5) {
            Actor_Kill(actor); // out of sight (collider not registered) or it does not break by hits: just remove it
            sStats.sceneryBroken++;
            sSceneryPending.erase(sSceneryPending.begin() + i);
            continue;
        }
        if (actor->id == ACTOR_OBJ_KIBAKO2) {
            // The large crate breaks (sound, pieces, drops) when Link rolls into it: the game flags it through home.rot.z
            if (pending.frames == 0) {
                actor->home.rot.z = 1;
                sStats.sceneryBroken++;
            }
        } else if (pending.frames < kSceneryInjectFrames && (pending.frames % 2) == 0) {
            // the very hit that broke it over there first; if that does not do it, what its collider accepts
            const uint32_t flags = (pending.dmg != 0 && pending.frames < 8) ? pending.dmg : BreakingDamageFlags(actor);
            if (flags != 0) {
                HitEvent hit;
                hit.col = 0;
                hit.elem = 0;
                hit.dmgFlags = flags;
                hit.effect = 0;
                hit.damage = 1;
                if (InjectHit(actor, hit, false) == HitResult::Applied && pending.frames == 0) {
                    sStats.sceneryBroken++;
                }
            }
        }
        pending.frames++;
        i++;
    }
}

} // namespace

// Called when something a partner did arrives (a flag, a break, a block, a torch, a web...): the probe notes it, so that
// what happens next in the room can be told apart from what our own Link did
void NoteRemoteCause(const char* what) {
    if (gPlayState == nullptr || !ProbeEnabled()) {
        return;
    }
    sLastRemoteFrame = static_cast<int64_t>(gPlayState->gameplayFrames);
    CoopLog("probe: cause %s", what);
}

void OnWorldActorKilled(void* actorPtr) {
    if (!WorldSyncActive()) {
        return;
    }
    Actor* actor = static_cast<Actor*>(actorPtr);
    if (actor == nullptr || actor->id == ACTOR_EN_KANBAN) {
        return; // (a sign is noticed by TickKanban: the pieces that fly off it are removed later and are not breaks)
    }
    // Only a break counts: the actor killed itself (its own update). A spawner removing its grass, the room unloading
    // or the actor failing to initialise are not breaks.
    if (actor != gCoopUpdatingActor || actor->init != nullptr) {
        return;
    }
    // What can break: the listed scenery, and ANY scenery / background actor that our attack had just hit (a crate, a
    // jar, a wall, a rock, a switch cover...): killed by itself right after taking a hit is a break.
    uint32_t dmg = 0;
    auto hit = sHitObjects.find(actor);
    if (hit != sHitObjects.end()) {
        dmg = hit->second;
    }
    if (!IsSceneryId(actor->id)) {
        return;
    }
    if (gPlayState->transitionTrigger != TRANS_TRIGGER_OFF) {
        return; // leaving the scene
    }
    std::lock_guard<std::recursive_mutex> lock(sMutex);
    AnnounceScenery(actor, dmg);
}

void OnWorldActorSpawned(void* actorPtr) {
    if (!WorldSyncActive()) {
        return;
    }
    Actor* actor = static_cast<Actor*>(actorPtr);
    if (actor == nullptr || !IsSceneryId(actor->id) || sSceneryDead.Empty()) {
        return;
    }
    std::lock_guard<std::recursive_mutex> lock(sMutex);
    if (SceneryIsDead(SceneryKeyOf(actor))) {
        Actor_Kill(actor); // the partner broke this one a moment ago, while it was not loaded here
        sStats.sceneryRemoved++;
    }
}

bool ShareWorldEnabled() {
    return WorldShareEnabled();
}

bool ShareWaterEnabled() {
    return WorldShareEnabled() && CVarGetInteger(CVAR_REMOTE_ANCHOR("Coop.ShareWaterLevel"), 1) != 0;
}

bool PlayerBusyForWorldEvent() {
    if (gPlayState == nullptr) {
        return false;
    }
    Player* player = GET_PLAYER(gPlayState);
    if (player == nullptr) {
        return false;
    }
    if (player->stateFlags1 & (PLAYER_STATE1_TALKING | PLAYER_STATE1_IN_CUTSCENE | PLAYER_STATE1_DEAD)) {
        return true;
    }
    return player->focusActor != nullptr &&
           (player->focusActor->category == ACTORCAT_ENEMY || player->focusActor->category == ACTORCAT_BOSS);
}

void BeginGuestSession(int fileNum) {
    if (CVarGetInteger(CVAR_REMOTE_ANCHOR("Coop.GuestSaveProtection"), 1) == 0 || fileNum < 0 || fileNum > 2) {
        return;
    }
    sGuestFile = fileNum;
    sCommitWrite = false;
    sSkippedSaves = 0;
    CoopLog("guest session on save file %d: the file on disk will not be written", fileNum + 1);
}

void EndGuestSession() {
    if (sGuestFile.exchange(-1) >= 0) {
        CoopLog("guest session ended (a save file was loaded)");
    }
    sCommitWrite = false;
}

void NoteGuestDroppedFlags(int count) {
    sGuestDropped = count;
}

int GuestDroppedFlags() {
    return sGuestDropped.load();
}

bool GuestSessionActive() {
    return sGuestFile.load() >= 0;
}

int GuestSkippedSaves() {
    return sSkippedSaves.load();
}

// Called by the save manager (maybe on its worker thread): only atomics here.
bool ShouldSkipSaveWrite(int fileNum) {
    const int guest = sGuestFile.load();
    if (guest < 0 || guest != fileNum) {
        return false;
    }
    if (sCommitWrite.exchange(false)) {
        sGuestFile = -1; // the player kept the world: this write goes through and the protection ends
        return false;
    }
    sSkippedSaves++;
    sSkippedNotice = true;
    return true;
}

// The player asked to keep the host's world: back up what is on disk (the player's own save) and write once.
void CommitGuestWorld() {
    const int file = sGuestFile.load();
    if (file < 0) {
        return;
    }
    // An empty file is better than overwriting: the player's own save and the host's world end up side by side
    for (int slot = 0; slot < 3; slot++) {
        if (slot != file && !SaveManager::Instance->SaveFile_Exist(slot)) {
            SaveManager::Instance->SaveFile(slot); // writes the world in memory to that file; the guest file is untouched
            Notification::Emit({ .message = "The host's world was saved in file " + std::to_string(slot + 1) +
                                            "; your own save (file " + std::to_string(file + 1) + ") was not changed" });
            CoopLog("guest world kept in the empty file %d (file %d untouched)", slot + 1, file + 1);
            return;
        }
    }
    BackupSave(file);
    sCommitWrite = true;
    SaveManager::Instance->SaveFile(file);
    Notification::Emit({ .message = "The host's world is now in your save (your previous one: Save/backup-coop)" });
}

void OnWorldSceneInit() {
    std::lock_guard<std::recursive_mutex> lock(sMutex);
    sRemoteRuntime.clear();
    sSceneryPending.clear();
    sGhostRequests.clear();
    sBombNet.clear();
    sBombs.clear();
    sKusaIntact.clear();
    sKanbanIntact.clear();
    sBombHeldBy.clear();
    sBossNews.clear();
    sBossTracks.clear();
    sBlocks.clear();
    sTorches.clear();
    sWebs.clear();
    sLifts.clear();
    sMotion.clear();
    sMotionNews.clear();
}

void HandleRemoteScenery(const nlohmann::json& payload) {
    int64_t scene, room, actorId, index, x, y, z;
    if (!payload.is_object() || !Json::GetInt(payload, "scene", 0, 0x7FFF, scene) ||
        !Json::GetInt(payload, "room", -1, 127, room) || !Json::GetInt(payload, "index", -1, 0x7FFF, index) ||
        !Json::GetInt(payload, "actorId", 0, 0x7FFF, actorId) || !Json::GetInt(payload, "x", -32768, 32767, x) ||
        !Json::GetInt(payload, "y", -32768, 32767, y) || !Json::GetInt(payload, "z", -32768, 32767, z)) {
        sStats.badPackets++;
        SPDLOG_WARN("[Coop] malformed SCENERY_BREAK packet ignored");
        return;
    }

    sStats.sceneryIn++;
    if (!FromSameInstance(payload)) {
        sStats.otherAgeIgnored++;
        return;
    }
    if (!WorldSyncActive()) {
        return;
    }

    NoteRemoteCause("scenery break");
    std::lock_guard<std::recursive_mutex> lock(sMutex);
    SceneryKey key;
    key.scene = static_cast<int32_t>(scene);
    key.actorId = static_cast<int32_t>(actorId);
    key.index = static_cast<int32_t>(index);
    key.x = static_cast<int32_t>(x);
    key.y = static_cast<int32_t>(y);
    key.z = static_cast<int32_t>(z);
    if (SceneryIsDead(key)) {
        return;
    }
    SceneryMarkDead(key, static_cast<int32_t>(room));
    if (key.scene == gPlayState->sceneNum && FindSceneryActor(key) != nullptr) {
        if (sSceneryPending.size() < 256) {
            PendingScenery pending;
            pending.key = key;
            auto dmgIt = payload.find("dmg");
            if (dmgIt != payload.end() && dmgIt->is_number_integer() && dmgIt->get<int64_t>() >= 0 &&
                dmgIt->get<int64_t>() <= 0xFFFFFFFFLL) {
                pending.dmg = static_cast<uint32_t>(dmgIt->get<int64_t>());
            }
            sSceneryPending.push_back(pending);
        }
        CoopLog("recv scenery break actor=0x%X at (%d,%d,%d) -> breaking the local copy", key.actorId, key.x, key.y,
                key.z);
    } else {
        CoopLog("recv scenery break actor=0x%X at (%d,%d,%d) (not loaded here, remembered)", key.actorId, key.x,
                key.y, key.z);
    }
}

void HandleRemoteObject(const nlohmann::json& payload) {
    int64_t kind, scene, room, actorId, index, ix, iy, iz, a, b, c;
    if (!payload.is_object() || !Json::GetInt(payload, "kind", 0, 4, kind) ||
        !Json::GetInt(payload, "scene", 0, 0x7FFF, scene) || !Json::GetInt(payload, "room", -1, 127, room) ||
        !Json::GetInt(payload, "index", -1, 0x7FFF, index) || !Json::GetInt(payload, "actorId", 0, 0x7FFF, actorId) ||
        !Json::GetInt(payload, "ix", -32768, 32767, ix) || !Json::GetInt(payload, "iy", -32768, 32767, iy) ||
        !Json::GetInt(payload, "iz", -32768, 32767, iz) || !Json::GetInt(payload, "a", -32768, 32767, a) ||
        !Json::GetInt(payload, "b", -32768, 32767, b) || !Json::GetInt(payload, "c", -32768, 32767, c) ||
        (kind == 0 && actorId != ACTOR_OBJ_OSHIHIKI) || (kind == 1 && actorId != ACTOR_OBJ_SYOKUDAI) || (kind >= 2 && kind <= 3 && actorId != ACTOR_BG_YDAN_SP) || (kind == 4 && actorId != ACTOR_OBJ_LIFT)) {
        sStats.badPackets++;
        SPDLOG_WARN("[Coop] malformed WORLD_OBJECT packet ignored");
        return;
    }
    if (!FromSameInstance(payload)) {
        sStats.otherAgeIgnored++;
        return;
    }
    if (!WorldSyncActive()) {
        return;
    }

    NoteRemoteCause("object");
    std::lock_guard<std::recursive_mutex> lock(sMutex);
    ObjectNews news;
    news.kind = static_cast<int32_t>(kind);
    news.scene = static_cast<int32_t>(scene);
    news.room = static_cast<int32_t>(room);
    news.index = static_cast<int32_t>(index);
    news.ix = static_cast<int32_t>(ix);
    news.iy = static_cast<int32_t>(iy);
    news.iz = static_cast<int32_t>(iz);
    news.a = static_cast<int32_t>(a);
    news.b = static_cast<int32_t>(b);
    news.c = static_cast<int32_t>(c);
    sObjectNews.Add(news, NowMs());
    sStats.objectsIn++;
    static const char* const kNames[5] = { "push block", "torch", "web", "web", "platform" };
    static const char* const kWhat[5] = { "stopped at a new place", "lit", "stretching", "burning", "collapsing" };
    CoopLog("recv %s (%d,%d,%d) %s", kNames[kind], news.ix, news.iy, news.iz, kWhat[kind]);
}

void HandleRemoteMotion(const nlohmann::json& payload) {
    int64_t scene, room;
    auto list = payload.is_object() ? payload.find("e") : payload.end();
    if (!payload.is_object() || !Json::GetInt(payload, "scene", 0, 0x7FFF, scene) ||
        !Json::GetInt(payload, "room", 0, 127, room) || list == payload.end() || !list->is_array() ||
        list->size() > kMaxMotionEntries) {
        sStats.badPackets++;
        SPDLOG_WARN("[Coop] malformed WORLD_MOTION packet ignored");
        return;
    }
    sStats.motionReceived++;
    if (!FromSameInstance(payload)) {
        sStats.otherAgeIgnored++;
        return;
    }
    if (!WorldSyncActive() || !SyncPositionsEnabled() || scene != gPlayState->sceneNum ||
        room != gPlayState->roomCtx.curRoom.num) {
        return;
    }

    uint32_t from = 0;
    if (payload.contains("clientId") && payload.at("clientId").is_number_unsigned()) {
        from = payload.at("clientId").get<uint32_t>();
    }

    std::lock_guard<std::recursive_mutex> lock(sMutex);
    const bool fromOwner = sPuppetRoom && from == sOwnerId;
    const int64_t frame = static_cast<int64_t>(gPlayState->gameplayFrames);
    for (const auto& item : *list) {
        if (!item.is_array() || item.size() != 17) {
            sStats.badPackets++;
            return;
        }
        double v[17];
        for (size_t i = 0; i < 17; i++) {
            if (!item[i].is_number()) {
                sStats.badPackets++;
                return;
            }
            v[i] = item[i].get<double>();
        }
        if (v[0] < 0 || v[0] > 0x7FFF) {
            continue;
        }
        const bool claim = v[16] != 0; // the sender is standing on it: he leads it, not the owner of the room
        std::array<int32_t, 5> key = { static_cast<int32_t>(v[0]), static_cast<int32_t>(v[13]),
                                       static_cast<int32_t>(v[1]), static_cast<int32_t>(v[2]),
                                       static_cast<int32_t>(v[3]) };
        auto existing = sMotionNews.find(key);
        const bool haveFreshClaim =
            existing != sMotionNews.end() && existing->second.claim && (frame + 1 - existing->second.frame) <= kMotionClaimHold;
        const uint32_t freshFrom = haveFreshClaim ? existing->second.from : 0;
        if (!AcceptMotionEntry(claim, fromOwner, haveFreshClaim, freshFrom, from)) {
            continue;
        }
        MotionNews& n = sMotionNews[key];
        n.x = static_cast<float>(v[4]);
        n.y = static_cast<float>(v[5]);
        n.z = static_cast<float>(v[6]);
        for (int i = 0; i < 3; i++) {
            n.rot[i] = static_cast<int16_t>(v[7 + i]);
            n.shape[i] = static_cast<int16_t>(v[10 + i]);
        }
        n.frame = frame + 1;
        n.age = static_cast<int64_t>(v[14]);
        n.active = v[15] != 0;
        n.claim = claim;
        n.from = from;
    }
    if (fromOwner) {
        sLastStateFrame[from] = frame; // the owner is alive and simulating this room
    }
}

void HandleRemoteBossPhase(const nlohmann::json& payload) {
    int64_t scene, room, actorId, index, action, health;
    if (!payload.is_object() || !Json::GetInt(payload, "scene", 0, 0x7FFF, scene) ||
        !Json::GetInt(payload, "room", 0, 127, room) || !Json::GetInt(payload, "actorId", 0, 0x7FFF, actorId) ||
        !Json::GetInt(payload, "index", 0, 0x7FFF, index) || !Json::GetInt(payload, "action", 0, 255, action) ||
        !Json::GetInt(payload, "health", -32768, 32767, health)) {
        sStats.badPackets++;
        SPDLOG_WARN("[Coop] malformed BOSS_PHASE packet ignored");
        return;
    }
    sStats.bossPhaseReceived++;
    if (!FromSameInstance(payload)) {
        sStats.otherAgeIgnored++;
        return;
    }
    if (!WorldSyncActive() || scene != gPlayState->sceneNum || room != gPlayState->roomCtx.curRoom.num) {
        return;
    }
    uint32_t from = 0;
    if (payload.contains("clientId") && payload.at("clientId").is_number_unsigned()) {
        from = payload.at("clientId").get<uint32_t>();
    }
    std::lock_guard<std::recursive_mutex> lock(sMutex);
    if (!sPuppetRoom || from != sOwnerId) {
        return; // only the owner of the room says what phase its boss is in
    }
    BossPhaseNews& news = sBossNews[{ static_cast<int32_t>(actorId), static_cast<int32_t>(index) }];
    news.action = static_cast<int>(action);
    news.frame = static_cast<int64_t>(gPlayState->gameplayFrames);
    // optional: where the owner's boss is in this phase (older senders do not have these)
    int64_t timer = -1, anim = -1;
    Json::GetInt(payload, "timer", 0, 32767, timer);
    Json::GetInt(payload, "anim", 0, 100000000, anim);
    news.timer = static_cast<int>(timer);
    news.anim = static_cast<int>(anim);
}

void HandleRemoteBomb(const nlohmann::json& payload) {
    int64_t scene, actorId, x, y, z, rotY, speed, velY, timer, netId, move;
    if (!payload.is_object() || !Json::GetInt(payload, "scene", 0, 0x7FFF, scene) ||
        !Json::GetInt(payload, "netId", 1, 0x7FFFFFFF, netId) || !Json::GetInt(payload, "move", 0, 2, move) ||
        !Json::GetInt(payload, "actorId", 0, 0x7FFF, actorId) || !Json::GetInt(payload, "x", -32768, 32767, x) ||
        !Json::GetInt(payload, "y", -32768, 32767, y) || !Json::GetInt(payload, "z", -32768, 32767, z) ||
        !Json::GetInt(payload, "rotY", -32768, 32767, rotY) ||
        !Json::GetInt(payload, "speed", -100000, 100000, speed) ||
        !Json::GetInt(payload, "velY", -100000, 100000, velY) || !Json::GetInt(payload, "timer", 0, 400, timer) ||
        (actorId != ACTOR_EN_BOM && actorId != ACTOR_EN_BOM_CHU)) {
        sStats.badPackets++;
        SPDLOG_WARN("[Coop] malformed BOMB_SPAWN packet ignored");
        return;
    }
    if (!FromSameInstance(payload)) {
        sStats.otherAgeIgnored++;
        return;
    }
    if (!WorldSyncActive() || scene != gPlayState->sceneNum) {
        return;
    }

    NoteRemoteCause("bomb");
    std::lock_guard<std::recursive_mutex> lock(sMutex);
    if (sGhostRequests.size() >= kMaxGhostRequests) {
        return;
    }
    GhostRequest req;
    req.actorId = static_cast<int32_t>(actorId);
    req.x = static_cast<float>(x);
    req.y = static_cast<float>(y);
    req.z = static_cast<float>(z);
    req.rotY = static_cast<int16_t>(rotY);
    req.speed = static_cast<float>(speed) / 100.0f;
    req.velY = static_cast<float>(velY) / 100.0f;
    req.timer = static_cast<int16_t>(GhostBombFuse(static_cast<int32_t>(timer))); // a few frames went by on the way
    req.netId = static_cast<uint32_t>(netId);
    req.mode = static_cast<int>(move);
    if (payload.contains("clientId") && payload.at("clientId").is_number_unsigned()) {
        req.from = payload.at("clientId").get<uint32_t>();
    }
    sGhostRequests.push_back(req);
    CoopLog("recv %s #%X at (%d,%d,%d) fuse=%d -> %s", actorId == ACTOR_EN_BOM ? "bomb" : "bombchu",
            static_cast<unsigned>(netId), static_cast<int>(x), static_cast<int>(y), static_cast<int>(z),
            static_cast<int>(timer), move == 2 ? "our copy follows his hand" : (move == 1 ? "moving our copy" : "spawning it here"));
}

// Runs right before each actor's update. Counts the updates of the mechanisms we follow and applies the phase plan: extra
// updates when we are behind the owner's copy, skipped ones when we are ahead.
void OnWorldShouldActorUpdate(void* actorPtr, bool* should) {
    if (should == nullptr || !*should || gPlayState == nullptr || sMotion.empty()) {
        return;
    }
    Actor* actor = static_cast<Actor*>(actorPtr);
    auto it = sMotion.find(actor);
    if (it == sMotion.end()) {
        return;
    }
    MotionTrack& track = it->second;
    if (track.skip > 0) {
        track.skip--;
        *should = false;
        return;
    }
    if (track.extra > 0 && sPhaseBudget > 0 && actor->update != nullptr) {
        const int n = std::min(track.extra, sPhaseBudget);
        track.extra = 0;
        sPhaseBudget -= n;
        Actor* previous = gCoopUpdatingActor;
        gCoopUpdatingActor = actor;
        for (int i = 0; i < n && actor->update != nullptr; i++) {
            actor->update(actor, gPlayState);
            track.age++;
        }
        gCoopUpdatingActor = previous;
    }
    track.age++;
}

// MARK: - Frame processing

// Stage 0: before CollisionCheck_Damage. Replays pending remote hits / defeats into the enemies' colliders.
// Stage 1: after it. Forces lethal damage for the enemies that must die.
void OnCollisionStage(int32_t stage) {
    if (gPlayState == nullptr) {
        return;
    }

    std::lock_guard<std::recursive_mutex> lock(sMutex);

    if (stage == 1) {
        CollectHitObjects();
        for (Actor* actor : sLethalTargets) {
            if (actor == nullptr || actor->update == nullptr) {
                continue;
            }
            if (actor->colChkInfo.damage < actor->colChkInfo.health) {
                actor->colChkInfo.damage = actor->colChkInfo.health;
            }
            actor->colChkInfo.damageEffect = 0;
        }
        sLethalTargets.clear();
        return;
    }

    // stage 0
    sFakeSlot = 0;
    sSentThisFrame = 0;
    sLethalTargets.clear();

    if (!SyncEnabled()) {
        sHits.clear();
        sKills.clear();
        sPuppetRoom = false;
        sWasOwner = false;
        ProcessWorldStage0();
        return;
    }

    UpdateOwnership();
    SendStates();

    // Defeats first: they use the lethal override and the fake-hit slots
    KillProcessStats killStats = ProcessKills(sKills, [&](KillEvent& kill, KillAction action) {
        Actor* actor = FindActorFor(kill.key, kill.byPos, kill.px, kill.py, kill.pz);
        if (actor != nullptr && kill.byPos) {
            MarkRemoteRuntime(actor); // its death is the partner's doing: not announced back
        }
        if (actor == nullptr) {
            CoopLog("defeat %s: local copy is gone (after %d frames)", KeyLabel(kill.key).c_str(), kill.frames);
            return KillStep::Gone;
        }
        if (actor->colChkInfo.health == 0) {
            // already dying through its own death sequence
            CoopLog("defeat %s: already dying by itself (after %d frames)", KeyLabel(kill.key).c_str(), kill.frames);
            return KillStep::Gone;
        }
        if (action == KillAction::ForceKill) {
            CoopLog("defeat %s: still alive after %d frames of lethal hits, removing it", KeyLabel(kill.key).c_str(),
                    kill.frames);
            Actor_Kill(actor);
            return KillStep::Forced;
        }

        HitEvent lethal;
        lethal.key = kill.key;
        lethal.damage = 8;
        HitResult result = InjectHit(actor, lethal, true);
        if (kill.frames == 0 || kill.frames == 20) { // first attempt, and one second later
            CoopLog("defeat %s: lethal hit %s (health=%u, frame %d)", KeyLabel(kill.key).c_str(),
                    result == HitResult::Applied ? "injected" : "NOT injected (no hittable collider)",
                    static_cast<unsigned>(actor->colChkInfo.health), kill.frames);
        }
        return KillStep::Working;
    });
    sStats.killsDone += killStats.done;
    sStats.killsForced += killStats.forced;
    sStats.killsGaveUp += killStats.gaveUp;
    if (killStats.gaveUp > 0) {
        CoopLog("gave up making %d enemy/boss copies die", killStats.gaveUp);
    }

    HitProcessStats hitStats = ProcessHits(sHits, [&](HitEvent& hit) {
        Actor* actor = FindActorFor(hit.key, hit.byPos, hit.px, hit.py, hit.pz);
        HitResult result = actor == nullptr ? HitResult::NotFound : InjectHit(actor, hit, false);
        if (result == HitResult::Applied && hit.byPos && actor != nullptr) {
            MarkRemoteRuntime(actor); // if this copy dies of the partner's hits, the partner's own copy dies too
        }
        if (result == HitResult::Applied) {
            CoopLog("applied hit %s elem=%d flags=%08X (health before=%u)", KeyLabel(hit.key).c_str(), hit.elem,
                    static_cast<unsigned>(hit.dmgFlags),
                    static_cast<unsigned>(actor != nullptr ? actor->colChkInfo.health : 0));
        } else if (hit.ttl <= 1) { // last attempt: say why it is being dropped
            if (result == HitResult::NotFound) {
                sStats.hitsNotFound++;
                CoopLog("hit DROPPED: %s does not exist on this device", KeyLabel(hit.key).c_str());
            } else {
                sStats.hitsNoCollider++;
                CoopLog("hit DROPPED: %s has no hittable collider", KeyLabel(hit.key).c_str());
            }
        }
        return result;
    });
    sStats.hitsApplied += hitStats.applied;
    sStats.hitsExpired += hitStats.expired;

    ProcessWorldStage0(); // scenery breaks and bombs of the partners (share the fake-hit slots used above)
}

// Called right after a room's actors were spawned (the setup actor indices are valid by now).
void OnSceneSpawnActors() {
    if (!SyncEnabled()) {
        return;
    }

    std::lock_guard<std::recursive_mutex> lock(sMutex);
    sPuppets.clear(); // a new room: the owner's old news is about other enemies

    // Keep the "already defeated" bookkeeping only for rooms somebody is in. When everybody has left a room it starts over,
    // so the enemies that come back when you leave and re-enter a room keep coming back (as in the original game).
    std::set<std::pair<int32_t, int32_t>> keepRooms;
    keepRooms.insert({ gPlayState->sceneNum, gPlayState->roomCtx.curRoom.num });
    for (auto& [clientId, client] : Anchor::Instance->clients) {
        if (client.online && client.isSaveLoaded && !client.self) {
            keepRooms.insert({ client.sceneNum, client.curRoomNum });
        }
    }
    sAnnounced.PurgeRoomsExcept(keepRooms);
    sRemoteDead.PurgeRoomsExcept(keepRooms);

    int keyedEnemies = 0;
    int keyedBosses = 0;
    int unkeyed = 0;

    const int categories[2] = { ACTORCAT_ENEMY, ACTORCAT_BOSS };
    for (int category : categories) {
        for (Actor* actor = gPlayState->actorCtx.actorLists[category].head; actor != nullptr; actor = actor->next) {
            if (actor->update == nullptr) {
                continue;
            }
            ActorKey key = MakeKey(actor);
            if (!key.IsValid()) {
                unkeyed++;
                continue;
            }

            // Written to coop-log.txt only: lets two devices' logs be compared to confirm they agree on the keys
            if (keyedEnemies + keyedBosses < 60) {
                std::string keyLine = "  key " + KeyLabel(key);
                AppendToFile(keyLine.c_str());
            }
            if (category == ACTORCAT_ENEMY) {
                keyedEnemies++;
            } else {
                keyedBosses++;
            }

            // The partner already defeated this one while we were somewhere else: it does not appear
            if (category == ACTORCAT_ENEMY && sRemoteDead.Remove(key)) {
                sAnnounced.Add(key);
                Actor_Kill(actor);
                sStats.presetDead++;
                CoopLog("enemy %s was already defeated by the partner, removed", KeyLabel(key).c_str());
                continue;
            }

            // A fresh incarnation of the enemy: its next defeat must be announced again
            sAnnounced.Remove(key);
        }
    }

    CoopLog("room loaded: scene=%d room=%d, %d enemies + %d bosses with sync keys, %d without", gPlayState->sceneNum,
            gPlayState->roomCtx.curRoom.num, keyedEnemies, keyedBosses, unkeyed);
}

// MARK: - Stage 2: enemies chase the closest of the two Links

void* EnemyTargetOverride(void* enemyPtr, void* localPlayerPtr) {
    if (!TargetingEnabled()) {
        return nullptr;
    }

    Anchor* anchor = Anchor::Instance;
    Actor* enemy = static_cast<Actor*>(enemyPtr);
    Actor* localActor = static_cast<Actor*>(localPlayerPtr);
    if (anchor == nullptr || !anchor->isConnected || gPlayState == nullptr || enemy == nullptr ||
        localActor == nullptr) {
        return nullptr;
    }

    // Leave the enemies alone while the local player is in a cutscene / dead: scripted behaviour must not change
    Player* localPlayer = reinterpret_cast<Player*>(localActor);
    if (localPlayer->stateFlags1 & (PLAYER_STATE1_DEAD | PLAYER_STATE1_IN_CUTSCENE | PLAYER_STATE1_TALKING)) {
        return nullptr;
    }

    auto distSq = [](const Actor* a, const Actor* b) {
        float dx = a->world.pos.x - b->world.pos.x;
        float dy = a->world.pos.y - b->world.pos.y;
        float dz = a->world.pos.z - b->world.pos.z;
        return dx * dx + dy * dy + dz * dz;
    };

    Actor* best = nullptr;
    float bestSq = FLT_MAX;
    for (auto& [clientId, client] : anchor->clients) {
        if (client.self || !client.online || !client.isSaveLoaded || client.sceneNum != gPlayState->sceneNum ||
            !SameInstance(client.linkAge)) {
            continue;
        }
        Player* remote = client.player;
        if (remote == nullptr || remote->actor.update == nullptr) {
            continue;
        }
        if (remote->actor.world.pos.y < -9000.0f || (remote->stateFlags1 & PLAYER_STATE1_DEAD)) {
            continue; // parked out of sight (other room / not shown) or dead
        }
        float sq = distSq(enemy, &remote->actor);
        if (sq < bestSq) {
            best = &remote->actor;
            bestSq = sq;
        }
    }

    if (best == nullptr || !PreferRemoteTarget(distSq(enemy, localActor), bestSq)) {
        return nullptr;
    }

    sStats.targetSwaps++;
    return best;
}

// MARK: - Partner hearts
//
// A button (chosen in the Anchor menu, L3 by default) shows the other Links' health as hearts over their heads, for as
// long as it is held and a moment afterwards. Drawn as billboards in the world (like the name tags), with the same
// heart textures and colours as the game's own life meter.

namespace {

enum HeartsButton : int {
    HEARTS_BTN_L3 = 0,
    HEARTS_BTN_R3 = 1,
    HEARTS_BTN_BACK = 2,
    HEARTS_BTN_DPAD_UP = 3,
    HEARTS_BTN_DPAD_DOWN = 4,
    HEARTS_BTN_KEY_H = 5,
    HEARTS_BTN_ALWAYS = 6,
    HEARTS_BTN_COUNT
};

int64_t sHeartsVisibleUntil = 0;
Vtx sHeartQuad[4];
bool sHeartQuadReady = false;

bool HeartsButtonDown() {
    int which = CVarGetInteger(CVAR_REMOTE_ANCHOR("Coop.HeartsButton"), HEARTS_BTN_L3);
    if (which == HEARTS_BTN_ALWAYS) {
        return true;
    }
    if (which == HEARTS_BTN_KEY_H) {
        const Uint8* keys = SDL_GetKeyboardState(nullptr);
        return keys != nullptr && keys[SDL_SCANCODE_H] != 0;
    }

    SDL_GameControllerButton button = SDL_CONTROLLER_BUTTON_LEFTSTICK;
    switch (which) {
        case HEARTS_BTN_R3:
            button = SDL_CONTROLLER_BUTTON_RIGHTSTICK;
            break;
        case HEARTS_BTN_BACK:
            button = SDL_CONTROLLER_BUTTON_BACK;
            break;
        case HEARTS_BTN_DPAD_UP:
            button = SDL_CONTROLLER_BUTTON_DPAD_UP;
            break;
        case HEARTS_BTN_DPAD_DOWN:
            button = SDL_CONTROLLER_BUTTON_DPAD_DOWN;
            break;
        default:
            break;
    }

    // Any controller the game has open (the game opens them through SDL as well)
    int count = SDL_NumJoysticks();
    for (int i = 0; i < count; i++) {
        SDL_GameController* controller = SDL_GameControllerFromInstanceID(SDL_JoystickGetDeviceInstanceID(i));
        if (controller != nullptr && SDL_GameControllerGetButton(controller, button) != 0) {
            return true;
        }
    }
    return false;
}

} // namespace

// Once per frame (OnGameFrameUpdate): is the button down? Keeps the hearts visible for a moment.
void TickHeartsButton() {
    if (Anchor::Instance == nullptr || gPlayState == nullptr) {
        return;
    }
    sHeartsVisibleUntil = HeartsVisibleUntil(HeartsButtonDown(), NowMs(), sHeartsVisibleUntil);
}

// At the end of the world drawing (OnPlayDrawEnd)
void DrawPartnerHearts() {
    Anchor* anchor = Anchor::Instance;
    if (anchor == nullptr || gPlayState == nullptr || !anchor->IsSaveLoaded() || NowMs() > sHeartsVisibleUntil) {
        return;
    }

    if (!sHeartQuadReady) {
        std::memset(sHeartQuad, 0, sizeof(sHeartQuad));
        Ship_CreateQuadVertexGroup(sHeartQuad, 0, 0, 16, 16, 0);
        sHeartQuadReady = true;
    }

    bool setup = false;
    for (auto& [clientId, client] : anchor->clients) {
        if (client.self || !client.online || !client.isSaveLoaded || client.player == nullptr ||
            client.sceneNum != gPlayState->sceneNum || client.healthCapacity < kHeartUnits ||
            !SameInstance(client.linkAge)) {
            continue;
        }

        if (!setup) {
            setup = true;
            CoopHearts_Setup();
        }

        // Just above the name tag (which sits 16 units over the highest of position / focus point)
        Actor* actor = &client.player->actor;
        float y = actor->world.pos.y;
        if (actor->flags & ACTOR_FLAG_ATTENTION_ENABLED) {
            y = std::max(y, actor->focus.pos.y);
        }
        CoopHearts_DrawRow(client, y + 16.0f + 20.0f, sHeartQuad);
    }
}

} // namespace Coop

static void CoopHearts_Setup() {
    GraphicsContext* gfxCtx = gPlayState->state.gfxCtx;
    OPEN_DISPS(gfxCtx);
    POLY_XLU_DISP = Gfx_SetupDL_39(POLY_XLU_DISP);
    gSPClearGeometryMode(POLY_XLU_DISP++, G_ZBUFFER); // visible through walls while the button is held
    gDPSetAlphaCompare(POLY_XLU_DISP++, G_AC_NONE);
    CLOSE_DISPS(gfxCtx);
}

static void CoopHearts_DrawRow(const AnchorClient& client, float baseY, Vtx* quad) {
    using namespace CoopCore;
    HeartLayout layout = LayoutHearts(client.health, client.healthCapacity);
    if (layout.total <= 0) {
        return;
    }

    static void* const kPartialTextures[3] = { (void*)gHeartQuarterTex, (void*)gHeartHalfTex,
                                               (void*)gHeartThreeQuarterTex };
    const float scale = 0.7f;
    const float spacing = 14.0f; // in heart pixels (a heart is 16 wide)
    const bool mirrored = CVarGetInteger(CVAR_ENHANCEMENT("MirroredWorld"), 0) != 0;
    GraphicsContext* gfxCtx = gPlayState->state.gfxCtx;
    Actor* actor = &client.player->actor;

    OPEN_DISPS(gfxCtx);
    for (int i = 0; i < layout.total; i++) {
        HeartSlot slot = SlotOfHeart(layout.total, i);
        HeartKind kind = KindOfHeart(layout, i);

        FrameInterpolation_RecordOpenChild(actor, 0x4800 + i);

        Matrix_Translate(actor->world.pos.x, baseY, actor->world.pos.z, MTXMODE_NEW);
        Matrix_ReplaceRotation(&gPlayState->billboardMtxF);
        Matrix_Scale(scale * (mirrored ? -1.0f : 1.0f), -scale, 1.0f, MTXMODE_APPLY);
        // the quad spans local y 0..16 (flipped by the negative scale): -16 puts its bottom edge on the row's baseline
        Matrix_Translate(slot.x * spacing - 8.0f, -16.0f - slot.row * spacing, 0.0f, MTXMODE_APPLY);
        gSPMatrix(POLY_XLU_DISP++, MATRIX_NEWMTX(gfxCtx), G_MTX_PUSH | G_MTX_LOAD | G_MTX_MODELVIEW);

        // Same colours and combiners as HealthMeter_Draw: full / empty hearts, and the partial one
        gDPPipeSync(POLY_XLU_DISP++);
        gDPSetPrimColor(POLY_XLU_DISP++, 0, 0, HEARTS_PRIM_R, HEARTS_PRIM_G, HEARTS_PRIM_B, 255);
        gDPSetEnvColor(POLY_XLU_DISP++, HEARTS_ENV_R, HEARTS_ENV_G, HEARTS_ENV_B, 255);
        void* texture = (void*)gHeartEmptyTex;
        if (kind == HeartKind::Partial) {
            texture = kPartialTextures[PartialTextureIndex(layout.fraction)];
            gDPSetCombineLERP(POLY_XLU_DISP++, ENVIRONMENT, PRIMITIVE, TEXEL0, PRIMITIVE, TEXEL0, 0, PRIMITIVE, 0,
                              ENVIRONMENT, PRIMITIVE, TEXEL0, PRIMITIVE, TEXEL0, 0, PRIMITIVE, 0);
        } else {
            texture = kind == HeartKind::Full ? (void*)gHeartFullTex : (void*)gHeartEmptyTex;
            gDPSetCombineLERP(POLY_XLU_DISP++, PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, TEXEL0, 0, PRIMITIVE, 0,
                              PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, TEXEL0, 0, PRIMITIVE, 0);
        }
        gDPLoadTextureBlock(POLY_XLU_DISP++, texture, G_IM_FMT_IA, G_IM_SIZ_8b, 16, 16, 0,
                            G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK,
                            G_TX_NOLOD, G_TX_NOLOD);
        gSPVertex(POLY_XLU_DISP++, (uintptr_t)quad, 4, 0);
        gSP1Quadrangle(POLY_XLU_DISP++, 0, 2, 3, 1, 0);
        gSPPopMatrix(POLY_XLU_DISP++, G_MTX_MODELVIEW);

        FrameInterpolation_RecordCloseChild();
    }
    CLOSE_DISPS(gfxCtx);
}

// MARK: - Hook registration

// Called at the end of Anchor::RegisterHooks, which runs whenever the connection state changes. The conditions are
// re-evaluated each time, so every hook below disappears when Anchor is disconnected.
void Anchor::RegisterCoopHooks() {
    COND_HOOK(OnCollisionDamage, isConnected,
              [](void* collider, void* info, float damage) { Coop::OnLocalDamage(collider, info, damage); });
    COND_HOOK(OnCollisionStage, isConnected, [](int32_t stage) { Coop::OnCollisionStage(stage); });
    COND_HOOK(OnEnemyDefeat, isConnected, [](void* actor) { Coop::OnLocalDefeat(actor); });
    COND_HOOK(OnBossDefeat, isConnected, [](void* actor) { Coop::OnLocalDefeat(actor); });
    COND_HOOK(OnSceneSpawnActors, isConnected, []() { Coop::OnSceneSpawnActors(); });
    COND_HOOK(OnActorUpdate, isConnected, [](void* actor) { Coop::OnActorUpdated(actor); });
    COND_HOOK(OnActorKill, isConnected, [](void* actor) { Coop::OnWorldActorKilled(actor); });
    COND_HOOK(ShouldActorUpdate, isConnected,
              [](void* actor, bool* should) { Coop::OnWorldShouldActorUpdate(actor, should); });
    COND_HOOK(OnActorSpawn, isConnected, [](void* actor) { Coop::OnWorldActorSpawned(actor); });
    COND_HOOK(OnSceneInit, isConnected, [](int16_t) { Coop::OnWorldSceneInit(); });
    COND_HOOK(OnPlayerHealthChange, isConnected, [](int16_t amount) { Coop::OnLocalHealthChange(amount); });
    COND_HOOK(OnGameFrameUpdate, isConnected, []() { Coop::OnFrame(); });
    COND_HOOK(OnPlayDrawEnd, isConnected, []() { Coop::DrawPartnerHearts(); });

    GameInteractor_SetActorTargetOverride(isConnected ? &Coop::EnemyTargetOverride : nullptr);
}
