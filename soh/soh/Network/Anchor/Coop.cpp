#include "Coop.h"
#include "Anchor.h"

#include <algorithm>
#include <cfloat>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <mutex>
#include <set>

#include <ship/Context.h>

#include "soh/ActorDB.h"
#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/Enhancements/game-interactor/GameInteractor_Hooks.h"
#include "soh/ObjectExtension/ActorListIndex.h"

extern "C" {
#include "macros.h"
#include "variables.h"
#include "functions.h"
extern PlayState* gPlayState;
}

namespace Coop {

using namespace CoopCore;

namespace {

constexpr int kFakeSlots = 24;        // injected hits per frame (extra ones wait for the next frame)
constexpr int kMaxSentPerFrame = 24;  // outgoing damage packets per frame

std::recursive_mutex sMutex;
DeadKeySet sAnnounced;  // defeats already communicated (sent or received) for the current incarnation of the enemy
DeadKeySet sRemoteDead; // defeats the partner reported for enemies that are not loaded here (yet)
std::vector<HitEvent> sHits;
std::vector<KillEvent> sKills;
std::vector<Actor*> sLethalTargets; // enemies hit with a forced-lethal hit this frame (only valid within one frame)
Stats sStats;
EventLog sLog;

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

bool PositionsSyncedFor(const Actor* actor) {
    if (actor->category == ACTORCAT_ENEMY) {
        return true;
    }
    return actor->category == ACTORCAT_BOSS && SyncBossPositionsEnabled();
}

// Ids of the other players that are in the same scene and room as this device
void RoomMembers(std::vector<uint32_t>& others) {
    others.clear();
    for (auto& [id, client] : Anchor::Instance->clients) {
        if (client.self || !client.online || !client.isSaveLoaded) {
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
        return;
    }

    sOwnerId = PickOwner(self, others);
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

void Reset() {
    std::lock_guard<std::recursive_mutex> lock(sMutex);
    sPuppets.clear();
    sPuppetRoom = false;
    sWasOwner = false;
    sAnnounced.Clear();
    sRemoteDead.Clear();
    sHits.clear();
    sKills.clear();
    sLethalTargets.clear();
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

    if (atInfo->toucher.dmgFlags == 0) {
        return;
    }

    Actor* target = collider->actor;
    if (damage <= 0.0f && target->colChkInfo.damageEffect == 0) {
        return; // the hit did nothing (e.g. the enemy is immune to this attack)
    }

    ActorKey key = MakeKey(target);
    if (!key.IsValid()) {
        return; // enemies created while playing (index -1) are not identifiable across devices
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
    if (!key.IsValid()) {
        return;
    }

    std::lock_guard<std::recursive_mutex> lock(sMutex);
    if (!sAnnounced.Add(key)) {
        return; // already communicated (or the partner is the one who told us)
    }

    KillEvent kill;
    kill.key = key;
    kill.isBoss = actor->category == ACTORCAT_BOSS;
    Anchor::Instance->SendPacket_ActorDefeated(kill);
    sStats.killsSent++;
    CoopLog("sent defeat %s%s", KeyLabel(key).c_str(), kill.isBoss ? " [boss]" : "");
}

// MARK: - Receiving (partner events -> local world)

void HandleRemoteState(const nlohmann::json& payload) {
    int32_t scene = 0, room = 0;
    std::vector<StateEntry> entries;
    if (!Json::StatesFromJson(payload, scene, room, entries)) {
        sStats.badPackets++;
        SPDLOG_WARN("[Coop] malformed ACTOR_STATE packet ignored");
        return;
    }
    sStats.statesReceived++;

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
    if (!SyncEnabled()) {
        return;
    }

    std::lock_guard<std::recursive_mutex> lock(sMutex);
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

// MARK: - Frame processing

// Stage 0: before CollisionCheck_Damage. Replays pending remote hits / defeats into the enemies' colliders.
// Stage 1: after it. Forces lethal damage for the enemies that must die.
void OnCollisionStage(int32_t stage) {
    if (gPlayState == nullptr) {
        return;
    }

    std::lock_guard<std::recursive_mutex> lock(sMutex);

    if (stage == 1) {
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
        return;
    }

    UpdateOwnership();
    SendStates();

    // Defeats first: they use the lethal override and the fake-hit slots
    KillProcessStats killStats = ProcessKills(sKills, [&](KillEvent& kill, KillAction action) {
        Actor* actor = FindActor(kill.key);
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
        Actor* actor = FindActor(hit.key);
        HitResult result = actor == nullptr ? HitResult::NotFound : InjectHit(actor, hit, false);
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
}

// Called right after a room's actors were spawned (the setup actor indices are valid by now).
void OnSceneSpawnActors() {
    if (!SyncEnabled()) {
        return;
    }

    std::lock_guard<std::recursive_mutex> lock(sMutex);
    sPuppets.clear(); // a new room: the owner's old news is about other enemies

    // Keep bookkeeping only for scenes somebody is in
    std::set<int32_t> keepScenes;
    keepScenes.insert(gPlayState->sceneNum);
    for (auto& [clientId, client] : Anchor::Instance->clients) {
        if (client.online && client.isSaveLoaded) {
            keepScenes.insert(client.sceneNum);
        }
    }
    sAnnounced.PurgeScenesExcept(keepScenes);
    sRemoteDead.PurgeScenesExcept(keepScenes);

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
        if (client.self || !client.online || !client.isSaveLoaded || client.sceneNum != gPlayState->sceneNum) {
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

} // namespace Coop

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

    GameInteractor_SetActorTargetOverride(isConnected ? &Coop::EnemyTargetOverride : nullptr);
}
