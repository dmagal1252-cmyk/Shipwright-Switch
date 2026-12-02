#pragma once

// CoopCore: game-agnostic pieces of the Anchor co-op layer (enemy damage/defeat sharing).
//
// This header deliberately depends only on the C++ standard library and nlohmann::json so it can be compiled and unit
// tested outside of the game (see tools/coop_core_test.cpp in the soh-coop project). Everything that touches actors,
// colliders or the Anchor connection lives in Coop.cpp.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <deque>
#include <mutex>
#include <set>
#include <string>
#include <tuple>
#include <vector>

#include <nlohmann/json.hpp>

namespace CoopCore {

// Game logic runs at 20 Hz, so 20 frames == 1 second.
constexpr int kHitTtlFrames = 20;         // how long a remote hit waits for the enemy's collider to be registered
constexpr int kKillLethalFrames = 40;     // regular enemy: frames of lethal hits before falling back to Actor_Kill
constexpr int kBossKillGiveUpFrames = 1200; // boss: keep trying for 60 s, never force-remove
constexpr size_t kMaxPendingHits = 256;
constexpr size_t kMaxPendingKills = 64;
constexpr size_t kMaxDeadKeys = 4096;
constexpr size_t kMaxLogLines = 24;

// Identifies "the same enemy" on every device: scene + room + actor id + index in the room's setup actor list.
// The setup list is generated from the same scene data everywhere, so the index matches across devices.
struct ActorKey {
    int32_t scene = -1;
    int32_t room = -1;
    int32_t actorId = -1;
    int32_t index = -1;

    bool IsValid() const {
        return scene >= 0 && room >= 0 && actorId >= 0 && index >= 0;
    }

    bool operator==(const ActorKey& o) const {
        return scene == o.scene && room == o.room && actorId == o.actorId && index == o.index;
    }

    bool operator<(const ActorKey& o) const {
        return std::tie(scene, room, actorId, index) < std::tie(o.scene, o.room, o.actorId, o.index);
    }

    std::string ToString() const {
        char buf[96];
        std::snprintf(buf, sizeof(buf), "scene=%d room=%d actor=0x%04X idx=%d", static_cast<int>(scene),
                      static_cast<int>(room), static_cast<unsigned>(actorId), static_cast<int>(index));
        return std::string(buf);
    }
};

// A hit dealt by a remote player's attack to an enemy, to be replayed on the local copy of that enemy.
struct HitEvent {
    ActorKey key;
    int32_t col = 0;  // ordinal of the AC collider among the actor's AC colliders (registration order)
    int32_t elem = 0; // element index inside that collider (JntSph / Tris), 0 for Cylinder / Quad
    uint32_t dmgFlags = 0;
    uint8_t effect = 0;
    uint8_t damage = 0;
    uint32_t fromClientId = 0;
    int ttl = kHitTtlFrames;
    // An enemy created while playing has no index in the room's actor list: it is told apart by its id and where it is.
    bool byPos = false;
    int32_t px = 0, py = 0, pz = 0;
};

// "This enemy was defeated on the sender's device": make the local copy die too.
struct KillEvent {
    ActorKey key;
    bool isBoss = false;
    uint32_t fromClientId = 0;
    int frames = 0; // frames spent trying so far
    bool byPos = false; // see HitEvent
    int32_t px = 0, py = 0, pz = 0;
};

// MARK: - Counters and event log (shown in the Anchor menu to diagnose from the device itself)

struct Stats {
    uint32_t hitsSent = 0;
    uint32_t hitsReceived = 0;
    uint32_t hitsApplied = 0;
    uint32_t hitsExpired = 0;
    uint32_t hitsNotFound = 0;   // expired because the enemy does not exist here
    uint32_t hitsNoCollider = 0; // expired because the enemy had no hittable collider (culled, invulnerable...)
    uint32_t killsSent = 0;
    uint32_t killsReceived = 0;
    uint32_t killsDone = 0;   // local copy confirmed gone (died or was already gone)
    uint32_t killsForced = 0; // fallback Actor_Kill used
    uint32_t killsGaveUp = 0;
    uint32_t presetDead = 0;  // enemies removed on spawn because the partner already defeated them
    uint32_t targetSwaps = 0; // enemy updates that used the remote player as target
    uint32_t healthSent = 0;      // PLAYER_HEALTH packets sent (our Link's health changed)
    uint32_t healthReceived = 0;
    uint32_t healthApplied = 0;
    uint32_t healSent = 0;        // healing noticed by watching the health value (potions, fairy, hearts)
    uint32_t bottleSent = 0;      // PLAYER_BOTTLE packets sent (a bottle's contents changed here)
    uint32_t bottleReceived = 0;
    uint32_t bottleApplied = 0;
    uint32_t bottleIgnored = 0;   // partner's change that did not fit our bottles (nothing to empty / no free bottle)
    uint32_t bottleCollapsed = 0; // the same bottle got by both players at once, counted once
    uint32_t healthCaughtUp = 0;  // enemy/boss copies whose life was lowered to the owner's (joining a fight in progress)
    uint32_t otherAgeIgnored = 0; // combat / position packets ignored because the sender is in another time (Link age)
    uint32_t flagsCaught = 0;     // quest flags the safety net found set without the hooks noticing, and sent
    uint32_t savesBackedUp = 0;   // copies of the save file made before a co-op session could change it
    uint32_t statesSent = 0;     // ACTOR_STATE packets sent (this device owned the room's enemies)
    uint32_t statesReceived = 0;  // ACTOR_STATE packets received
    uint32_t puppetFrames = 0;    // enemy updates that followed the owner's position
    uint32_t ownerRooms = 0;      // times this device became the owner of a room's enemies
    uint32_t sceneryOut = 0;      // grass / pots / rocks / crates broken here and announced
    uint32_t sceneryIn = 0;       // the same, reported by a partner
    uint32_t sceneryBroken = 0;   // partner's breaks applied to our copy (hit injected or removed)
    uint32_t sceneryRemoved = 0;  // copies removed on spawn because the partner had already broken them
    uint32_t bombsOut = 0;        // bombs / bombchus thrown or placed here and announced
    uint32_t bombsIn = 0;         // partner's bombs / bombchus spawned here
    uint32_t objectsOut = 0;      // push blocks that stopped / torches lit here and announced
    uint32_t objectsIn = 0;       // the same, reported by a partner
    uint32_t motionSent = 0;      // WORLD_MOTION packets sent (this device owned the room)
    uint32_t motionReceived = 0;  // WORLD_MOTION packets received
    uint32_t motionSnaps = 0;     // mechanisms pulled to the owner's place
    uint32_t motionBigSnaps = 0;  // ... of which were more than 12 units off (out of phase)
    uint32_t motionPhaseFixes = 0; // times a mechanism's phase was corrected (sped up or held back)
    uint32_t bossPhaseSent = 0;     // BOSS_PHASE packets sent (this device owned the boss room)
    uint32_t bossPhaseReceived = 0;
    uint32_t bossPhaseOutOfStep = 0; // times our copy of a boss stayed in another phase than the owner's for over 2 s
    uint32_t bossPhaseForced = 0;    // times our copy of Gohma was put in the owner's phase (stuck for 250 ms)
    uint32_t bombDisputes = 0;      // two players grabbed the same bomb at once (the lower id kept it)
    uint32_t badPackets = 0;
};

class EventLog {
  public:
    void Add(const std::string& line) {
        std::lock_guard<std::mutex> lock(mutex);
        lines.push_back(line);
        while (lines.size() > kMaxLogLines) {
            lines.pop_front();
        }
    }

    std::vector<std::string> Snapshot() const {
        std::lock_guard<std::mutex> lock(mutex);
        return std::vector<std::string>(lines.begin(), lines.end());
    }

    void Clear() {
        std::lock_guard<std::mutex> lock(mutex);
        lines.clear();
    }

  private:
    mutable std::mutex mutex;
    std::deque<std::string> lines;
};

// MARK: - Wire format

namespace Json {

inline bool GetInt(const nlohmann::json& j, const char* name, int64_t lo, int64_t hi, int64_t& out) {
    auto it = j.find(name);
    if (it == j.end() || !it->is_number_integer()) {
        return false;
    }
    int64_t v = it->get<int64_t>();
    if (v < lo || v > hi) {
        return false;
    }
    out = v;
    return true;
}

inline void KeyToJson(const ActorKey& k, nlohmann::json& j) {
    j["scene"] = k.scene;
    j["room"] = k.room;
    j["actorId"] = k.actorId;
    j["index"] = k.index;
}

inline bool KeyFromJson(const nlohmann::json& j, ActorKey& k) {
    int64_t scene, room, actorId, index;
    if (!j.is_object() || !GetInt(j, "scene", 0, 0x7FFF, scene) || !GetInt(j, "room", 0, 127, room) ||
        !GetInt(j, "actorId", 0, 0x7FFF, actorId) || !GetInt(j, "index", 0, 0x7FFF, index)) {
        return false;
    }
    k.scene = static_cast<int32_t>(scene);
    k.room = static_cast<int32_t>(room);
    k.actorId = static_cast<int32_t>(actorId);
    k.index = static_cast<int32_t>(index);
    return true;
}

// Events about an enemy without an index (created while playing): index -1 plus where the enemy was.
inline void PosToJson(bool byPos, int32_t px, int32_t py, int32_t pz, nlohmann::json& j) {
    if (byPos) {
        j["index"] = -1;
        j["px"] = px;
        j["py"] = py;
        j["pz"] = pz;
    }
}

inline bool EventKeyFromJson(const nlohmann::json& j, ActorKey& k, bool& byPos, int32_t& px, int32_t& py, int32_t& pz) {
    byPos = false;
    int64_t scene, room, actorId, index;
    if (!j.is_object() || !GetInt(j, "scene", 0, 0x7FFF, scene) || !GetInt(j, "room", 0, 127, room) ||
        !GetInt(j, "actorId", 0, 0x7FFF, actorId) || !GetInt(j, "index", -1, 0x7FFF, index)) {
        return false;
    }
    if (index < 0) {
        int64_t x, y, z;
        if (!GetInt(j, "px", -32768, 32767, x) || !GetInt(j, "py", -32768, 32767, y) ||
            !GetInt(j, "pz", -32768, 32767, z)) {
            return false; // no index and no place: nothing to find it by
        }
        byPos = true;
        px = static_cast<int32_t>(x);
        py = static_cast<int32_t>(y);
        pz = static_cast<int32_t>(z);
    }
    k.scene = static_cast<int32_t>(scene);
    k.room = static_cast<int32_t>(room);
    k.actorId = static_cast<int32_t>(actorId);
    k.index = static_cast<int32_t>(index);
    return true;
}

inline void HitToJson(const HitEvent& h, nlohmann::json& j) {
    KeyToJson(h.key, j);
    PosToJson(h.byPos, h.px, h.py, h.pz, j);
    j["col"] = h.col;
    j["elem"] = h.elem;
    j["dmgFlags"] = h.dmgFlags;
    j["effect"] = h.effect;
    j["damage"] = h.damage;
}

inline bool HitFromJson(const nlohmann::json& j, HitEvent& h) {
    int64_t col, elem, dmgFlags, effect, damage;
    if (!EventKeyFromJson(j, h.key, h.byPos, h.px, h.py, h.pz) || !GetInt(j, "col", 0, 63, col) || !GetInt(j, "elem", 0, 255, elem) ||
        !GetInt(j, "dmgFlags", 0, 0xFFFFFFFFLL, dmgFlags) || !GetInt(j, "effect", 0, 255, effect) ||
        !GetInt(j, "damage", 0, 255, damage)) {
        return false;
    }
    h.col = static_cast<int32_t>(col);
    h.elem = static_cast<int32_t>(elem);
    h.dmgFlags = static_cast<uint32_t>(dmgFlags);
    h.effect = static_cast<uint8_t>(effect);
    h.damage = static_cast<uint8_t>(damage);
    h.ttl = kHitTtlFrames;
    return true;
}

inline void KillToJson(const KillEvent& k, nlohmann::json& j) {
    KeyToJson(k.key, j);
    PosToJson(k.byPos, k.px, k.py, k.pz, j);
    j["boss"] = k.isBoss;
}

inline bool KillFromJson(const nlohmann::json& j, KillEvent& k) {
    if (!EventKeyFromJson(j, k.key, k.byPos, k.px, k.py, k.pz)) {
        return false;
    }
    auto it = j.find("boss");
    k.isBoss = (it != j.end() && it->is_boolean()) ? it->get<bool>() : false;
    k.frames = 0;
    return true;
}

} // namespace Json

// MARK: - Dead enemy bookkeeping

// Keys of enemies already defeated (by us or by the partner). Used for echo prevention and so that enemies the partner
// killed before we loaded the room are removed when the room spawns.
class DeadKeySet {
  public:
    // Returns true if the key was newly added.
    bool Add(const ActorKey& key) {
        if (!key.IsValid()) {
            return false;
        }
        if (keys.size() >= kMaxDeadKeys) {
            keys.clear(); // extremely unlikely; losing history only costs a missed "already dead" removal
        }
        return keys.insert(key).second;
    }

    bool Contains(const ActorKey& key) const {
        return keys.find(key) != keys.end();
    }

    // Returns true if the key was present.
    bool Remove(const ActorKey& key) {
        return keys.erase(key) > 0;
    }

    // Drops every key whose (scene, room) is not in keepRooms. Returns how many were removed.
    // A defeat only matters while somebody is in the room where it happened: once everybody has left, the room starts over
    // (enemies that come back when you leave and re-enter must keep coming back).
    size_t PurgeRoomsExcept(const std::set<std::pair<int32_t, int32_t>>& keepRooms) {
        size_t removed = 0;
        for (auto it = keys.begin(); it != keys.end();) {
            if (keepRooms.find({ it->scene, it->room }) == keepRooms.end()) {
                it = keys.erase(it);
                removed++;
            } else {
                ++it;
            }
        }
        return removed;
    }

    // Drops every key whose scene is not in keepScenes. Returns how many were removed.
    size_t PurgeScenesExcept(const std::set<int32_t>& keepScenes) {
        size_t removed = 0;
        for (auto it = keys.begin(); it != keys.end();) {
            if (keepScenes.find(it->scene) == keepScenes.end()) {
                it = keys.erase(it);
                removed++;
            } else {
                ++it;
            }
        }
        return removed;
    }

    size_t Size() const {
        return keys.size();
    }

    void Clear() {
        keys.clear();
    }

  private:
    std::set<ActorKey> keys;
};

// MARK: - Pending queues

enum class HitResult {
    Applied,  // injected into the enemy's collider; remove from the queue
    NotFound, // enemy not present (yet); keep until TTL runs out
    Retry,    // enemy present but its collider is not ready this frame; keep until TTL runs out
};

struct HitProcessStats {
    int applied = 0;
    int expired = 0;
};

// Calls apply(HitEvent&) -> HitResult for every pending hit, removing applied and expired ones.
template <typename Fn> HitProcessStats ProcessHits(std::vector<HitEvent>& hits, Fn&& apply) {
    HitProcessStats stats;
    for (auto it = hits.begin(); it != hits.end();) {
        HitResult result = apply(*it);
        if (result == HitResult::Applied) {
            stats.applied++;
            it = hits.erase(it);
            continue;
        }
        if (--it->ttl <= 0) {
            stats.expired++;
            it = hits.erase(it);
            continue;
        }
        ++it;
    }
    return stats;
}

// Adds to a bounded queue; drops the oldest entry when full. Returns true if something was dropped.
template <typename T> bool PushBounded(std::vector<T>& queue, const T& value, size_t maxSize) {
    bool dropped = false;
    if (queue.size() >= maxSize) {
        queue.erase(queue.begin());
        dropped = true;
    }
    queue.push_back(value);
    return dropped;
}

enum class KillAction {
    Inject,    // keep injecting lethal hits
    ForceKill, // fallback: remove the actor (regular enemies only)
    GiveUp,    // stop trying (bosses)
};

inline KillAction NextKillAction(const KillEvent& kill) {
    if (kill.isBoss) {
        return kill.frames >= kBossKillGiveUpFrames ? KillAction::GiveUp : KillAction::Inject;
    }
    return kill.frames >= kKillLethalFrames ? KillAction::ForceKill : KillAction::Inject;
}

struct KillProcessStats {
    int done = 0;
    int forced = 0;
    int gaveUp = 0;
};

enum class KillStep {
    Gone,    // local copy no longer exists / is dead: finished
    Working, // still alive, lethal hit injected (or tried) this frame
    Forced,  // the callback force-removed it
};

// Calls step(KillEvent&, KillAction) -> KillStep for every pending kill; handles frame counting and removal.
template <typename Fn> KillProcessStats ProcessKills(std::vector<KillEvent>& kills, Fn&& step) {
    KillProcessStats stats;
    for (auto it = kills.begin(); it != kills.end();) {
        KillAction action = NextKillAction(*it);
        if (action == KillAction::GiveUp) {
            stats.gaveUp++;
            it = kills.erase(it);
            continue;
        }
        KillStep result = step(*it, action);
        if (result == KillStep::Gone) {
            stats.done++;
            it = kills.erase(it);
        } else if (result == KillStep::Forced) {
            stats.forced++;
            it = kills.erase(it);
        } else {
            it->frames++;
            ++it;
        }
    }
    return stats;
}

// MARK: - Shared health (Link's damage and healing are applied to every player of the team)

constexpr int kMaxHealthDelta = 320; // 20 hearts, in the game's units of 1/16 heart

namespace Json {

// kill = the sender's Link just died (used by the "shared death" mode; delta is then just informative)
inline void HealthToJson(int32_t delta, bool kill, nlohmann::json& j) {
    j["delta"] = delta;
    j["kill"] = kill;
}

inline bool HealthFromJson(const nlohmann::json& j, int32_t& delta, bool& kill) {
    int64_t d;
    if (!j.is_object() || !GetInt(j, "delta", -kMaxHealthDelta, kMaxHealthDelta, d) || d == 0) {
        return false;
    }
    delta = static_cast<int32_t>(d);
    auto it = j.find("kill");
    kill = (it != j.end() && it->is_boolean()) ? it->get<bool>() : false;
    return true;
}

} // namespace Json

// How the room treats Link's health (chosen by the host in the Anchor menu)
enum HealthMode : uint8_t {
    HEALTH_INDEPENDENT = 0,  // every Link has its own health (default Anchor behaviour)
    HEALTH_SHARED = 1,       // damage and healing are applied to everybody; whoever reaches 0 takes the others along
    HEALTH_SHARED_DEATH = 2, // health stays separate, but when one Link dies the others die too
};

// New health after applying a shared change: never below 0 or above the capacity, and a Link that is already dead
// (health 0) is not healed by a partner's potion.
inline int32_t ApplyHealthDelta(int32_t health, int32_t capacity, int32_t delta) {
    if (health <= 0 && delta > 0) {
        return 0;
    }
    int32_t result = health + delta;
    if (result < 0) {
        result = 0;
    }
    if (result > capacity) {
        result = capacity;
    }
    return result;
}

// Healing that does not go through Health_ChangeBy (potions, a revival fairy, the "healthAccumulator" that refills the
// hearts a few units per frame) is noticed by watching the health value itself. A rise is reported as ONE change once
// it has stopped rising for a few frames. Changes already reported by the game's own hook (Rebase) and changes applied
// from the partner (Rebase) are not counted again.
constexpr int kHealFlushFrames = 3;

class HealthWatcher {
  public:
    // Call once per frame. Returns the amount of healing to share (0 = nothing to report yet).
    int32_t Tick(int32_t health, int32_t frame) {
        if (!hasLast_) {
            last_ = health;
            hasLast_ = true;
            return 0;
        }
        if (health > last_) {
            pending_ += health - last_;
            lastRise_ = frame;
        }
        last_ = health;
        if (pending_ > 0 && frame - lastRise_ >= kHealFlushFrames) {
            int32_t out = pending_ > kMaxHealthDelta ? kMaxHealthDelta : pending_;
            pending_ = 0;
            return out;
        }
        return 0;
    }
    // The current health was already accounted for (reported by the hook, or set by a partner's packet).
    void Rebase(int32_t health) {
        last_ = health < 0 ? 0 : health;
        hasLast_ = true;
    }
    void Reset() {
        hasLast_ = false;
        last_ = 0;
        pending_ = 0;
        lastRise_ = 0;
    }
    int32_t Pending() const {
        return pending_;
    }

  private:
    bool hasLast_ = false;
    int32_t last_ = 0;
    int32_t pending_ = 0;
    int32_t lastRise_ = 0;
};

// MARK: - Save backup (copy of the save file the first time a co-op session could change it)

constexpr int kSaveBackupsKept = 10; // per save file
// A flapping connection (drops and reconnects every few seconds) must not copy the save over and over: the same save file
// is backed up at most once in this interval, whatever happens to the connection.
constexpr int64_t kSaveBackupMinIntervalMs = 30LL * 60 * 1000;

inline bool ShouldBackupSave(bool hasPrevious, int64_t lastMs, int64_t nowMs) {
    return !hasPrevious || nowMs - lastMs >= kSaveBackupMinIntervalMs || nowMs < lastMs;
}

// "file2-20261130-193512.sav": file number is 1-based (as on disk); the stamp sorts in time order.
inline std::string BackupFileName(int fileNum1Based, const std::string& stamp) {
    return "file" + std::to_string(fileNum1Based) + "-" + stamp + ".sav";
}

inline bool IsBackupOf(const std::string& name, int fileNum1Based) {
    std::string prefix = "file" + std::to_string(fileNum1Based) + "-";
    return name.size() > prefix.size() + 4 && name.compare(0, prefix.size(), prefix) == 0 &&
           name.compare(name.size() - 4, 4, ".sav") == 0;
}

// Names (of the same save file) to delete so that only the `keep` newest remain. Never returns the newest ones.
inline std::vector<std::string> BackupsToDelete(std::vector<std::string> names, int fileNum1Based, int keep) {
    std::vector<std::string> mine;
    for (auto& n : names) {
        if (IsBackupOf(n, fileNum1Based)) {
            mine.push_back(n);
        }
    }
    std::sort(mine.begin(), mine.end());
    std::vector<std::string> out;
    if (keep < 0) {
        keep = 0;
    }
    if (static_cast<int>(mine.size()) > keep) {
        out.assign(mine.begin(), mine.end() - keep);
    }
    return out;
}

// MARK: - Quest flags safety net (NPC dialogue / quest progress that the game sets without telling the sync hooks)
//
// Almost every quest flag (eventChkInf, itemGetInf, infTable) is set through Flags_Set* functions that already fire the
// "flag set" hook, which sends SET_FLAG. A few places write the flag arrays directly; to be sure nothing is missed, the
// arrays are compared every few frames and any bit that became set without the hook noticing is sent as well.

constexpr int kFlagWatchIntervalFrames = 20;

// Flag numbers (array index * 16 + bit, as the game numbers them) of the bits that are set in `cur` but not in `snap`.
inline std::vector<int> NewlySetFlags(const uint16_t* snap, const uint16_t* cur, int count) {
    std::vector<int> out;
    for (int i = 0; i < count; i++) {
        uint16_t added = static_cast<uint16_t>(cur[i] & ~snap[i]);
        for (int bit = 0; added != 0 && bit < 16; bit++) {
            if (added & (1u << bit)) {
                out.push_back(i * 16 + bit);
            }
        }
    }
    return out;
}

// Marks one flag as already known (sent by the hook, or applied from a partner) so the safety net does not repeat it.
inline void MarkFlagKnown(uint16_t* snap, int count, int flag) {
    int idx = flag >> 4;
    if (flag >= 0 && idx < count) {
        snap[idx] = static_cast<uint16_t>(snap[idx] | (1u << (flag & 0xF)));
    }
}

inline void MarkFlagCleared(uint16_t* snap, int count, int flag) {
    int idx = flag >> 4;
    if (flag >= 0 && idx < count) {
        snap[idx] = static_cast<uint16_t>(snap[idx] & ~(1u << (flag & 0xF)));
    }
}

// MARK: - Partner hearts (hold a button to see the other Links' health as hearts above their heads)

constexpr int kHeartUnits = 16;      // one heart = 16 health units
constexpr int kMaxHeartsShown = 20;  // the game never goes beyond 20 hearts
constexpr int kHeartsPerRow = 10;
constexpr int64_t kHeartsLingerMs = 2500; // the hearts stay a moment after the button is released

enum class HeartKind { Full, Partial, Empty };

struct HeartLayout {
    int total = 0;    // hearts in the container (health capacity)
    int full = 0;     // completely filled hearts
    int fraction = 0; // units (1..15) filling the next, partial heart; 0 = no partial heart
};

inline HeartLayout LayoutHearts(int health, int capacity) {
    HeartLayout l;
    if (capacity < 0) {
        capacity = 0;
    }
    l.total = capacity / kHeartUnits;
    if (l.total > kMaxHeartsShown) {
        l.total = kMaxHeartsShown;
    }
    if (health < 0) {
        health = 0;
    }
    if (health > l.total * kHeartUnits) {
        health = l.total * kHeartUnits;
    }
    l.full = health / kHeartUnits;
    l.fraction = health % kHeartUnits;
    return l;
}

inline HeartKind KindOfHeart(const HeartLayout& l, int index) {
    if (index < l.full) {
        return HeartKind::Full;
    }
    if (index == l.full && l.fraction > 0) {
        return HeartKind::Partial;
    }
    return HeartKind::Empty;
}

// Which partial texture the game uses for `fraction` units: 0 = quarter (1..5), 1 = half (6..10), 2 = three quarters (11..15)
inline int PartialTextureIndex(int fraction) {
    if (fraction <= 5) {
        return 0;
    }
    return fraction <= 10 ? 1 : 2;
}

// Position of heart `index` in the block above the head, in heart units: x centered per row, rows stacked upward.
struct HeartSlot {
    float x = 0; // heart units (multiply by the spacing); 0 = centre of the row
    int row = 0;
};

inline HeartSlot SlotOfHeart(int total, int index) {
    HeartSlot s;
    s.row = index / kHeartsPerRow;
    int inRow = total - s.row * kHeartsPerRow;
    if (inRow > kHeartsPerRow) {
        inRow = kHeartsPerRow;
    }
    s.x = (index % kHeartsPerRow) - (inRow - 1) / 2.0f;
    return s;
}

// The hearts are visible while the button is held and for a moment afterwards. `until` is the time (ms) up to which they
// stay visible; returns the new `until`.
inline int64_t HeartsVisibleUntil(bool buttonDown, int64_t nowMs, int64_t until) {
    return buttonDown ? nowMs + kHeartsLingerMs : until;
}

// MARK: - Bottles (what is inside the bottles is shared; a bottle that both players get is counted once)

constexpr int kBottleSlots = 4;
constexpr int64_t kBottleGrantWindowMs = 6000;

// The game's item ids that matter here (passed in so this file does not depend on the game headers)
struct BottleIds {
    uint8_t none;     // ITEM_NONE: no bottle in that slot
    uint8_t empty;    // ITEM_BOTTLE: bottle without contents
    uint8_t excluded; // ITEM_LETTER_RUTO: handled by its own flags, never synchronised here
};

// A slot "state" is either an empty bottle or a bottle with contents (fairy, potion, milk, bug...)
inline bool IsBottleState(uint8_t id, const BottleIds& ids) {
    return id != ids.none && id != ids.excluded;
}

struct BottleChange {
    uint8_t from = 0; // what was in the bottle (empty bottle for a fill)
    uint8_t to = 0;   // what is in it now (empty bottle for a consumption)
};

inline bool BottleChangeValid(uint8_t from, uint8_t to, const BottleIds& ids) {
    return from != to && IsBottleState(from, ids) && IsBottleState(to, ids);
}

// Contents that changed between two snapshots of the four bottle slots. A bottle that appears or disappears is not a
// content change (it comes through the normal item sharing), nor is Ruto's letter.
inline int DiffBottles(const uint8_t* prev, const uint8_t* cur, const BottleIds& ids, BottleChange* out, int maxOut) {
    int n = 0;
    for (int i = 0; i < kBottleSlots && n < maxOut; i++) {
        if (BottleChangeValid(prev[i], cur[i], ids)) {
            out[n].from = prev[i];
            out[n].to = cur[i];
            n++;
        }
    }
    return n;
}

// The slot where a partner's change (from -> to) can be applied: the first one that holds `from`. -1 = none.
inline int FindBottleSlot(const uint8_t* items, uint8_t from) {
    for (int i = 0; i < kBottleSlots; i++) {
        if (items[i] == from) {
            return i;
        }
    }
    return -1;
}

// Remembers when a bottle was handed out locally and by a partner. Two players opening the same chest (or finishing the
// same quest) at about the same time must end up with ONE bottle, not two: the second grant within the window is
// recognised as the same bottle. Grants of the same origin (e.g. a queue replayed after reconnecting) never collapse.
class BottleGrantWindow {
  public:
    void NoteLocal(int64_t nowMs) {
        local_ = nowMs;
    }
    void NoteRemote(int64_t nowMs) {
        remote_ = nowMs;
    }
    // A partner's bottle arrived. True = it is the bottle we just got ourselves, so it must be ignored.
    bool CollapseRemote(int64_t nowMs) {
        if (nowMs - local_ <= kBottleGrantWindowMs) {
            local_ = kNever;
            return true;
        }
        return false;
    }
    // We just got a bottle. True = a partner's identical bottle arrived a moment ago, so ours must be taken back.
    bool CollapseLocal(int64_t nowMs) {
        if (nowMs - remote_ <= kBottleGrantWindowMs) {
            remote_ = kNever;
            return true;
        }
        return false;
    }
    void Reset() {
        local_ = kNever;
        remote_ = kNever;
    }

  private:
    static constexpr int64_t kNever = -(static_cast<int64_t>(1) << 60);
    int64_t local_ = kNever;
    int64_t remote_ = kNever;
};

namespace Json {

inline void BottleToJson(uint8_t from, uint8_t to, nlohmann::json& j) {
    j["from"] = from;
    j["to"] = to;
}

inline bool BottleFromJson(const nlohmann::json& j, uint8_t& from, uint8_t& to) {
    int64_t f, t;
    if (!j.is_object() || !GetInt(j, "from", 0, 255, f) || !GetInt(j, "to", 0, 255, t)) {
        return false;
    }
    from = static_cast<uint8_t>(f);
    to = static_cast<uint8_t>(t);
    return true;
}

} // namespace Json

// MARK: - Enemy position sync (stage 3): one owner simulates, the others follow

constexpr size_t kMaxStateEntries = 96;     // enemies per ACTOR_STATE packet
constexpr int kStateSendIntervalFrames = 2; // 20 Hz game logic -> 10 packets per second
constexpr int kStateStaleFrames = 12;       // 0.6 s without news from the owner: simulate locally again
constexpr float kPuppetLerp = 0.5f;         // fraction of the distance to the owner's position covered per frame
constexpr float kPuppetSnapDistance = 150.0f; // farther than this: jump to the owner's position at once

struct StateEntry {
    int32_t actorId = -1;
    int32_t index = -1;
    float x = 0, y = 0, z = 0;
    int32_t rotY = 0;      // world.rot.y (s16)
    int32_t shapeRotY = 0; // shape.rot.y (s16)
    int32_t health = -1;   // colChkInfo.health (u8), -1 = unknown. Lets a player who joins a fight catch up with its life.
};

// Latest news about an enemy from its owner, kept by the other devices.
struct PuppetState {
    float x = 0, y = 0, z = 0;
    int32_t rotY = 0;
    int32_t shapeRotY = 0;
    int32_t health = -1;
    uint32_t fromClientId = 0;
    int64_t receivedFrame = 0;
};

namespace Json {

inline double Round1(double v) {
    return std::floor(v * 10.0 + 0.5) / 10.0;
}

// Entries travel as arrays [actorId, index, x, y, z, rotY, shapeRotY, health] to keep the packet small (7 fields = no health).
inline void StatesToJson(int32_t scene, int32_t room, const std::vector<StateEntry>& entries, nlohmann::json& j) {
    j["scene"] = scene;
    j["room"] = room;
    nlohmann::json list = nlohmann::json::array();
    for (const StateEntry& e : entries) {
        list.push_back(nlohmann::json::array(
            { e.actorId, e.index, Round1(e.x), Round1(e.y), Round1(e.z), e.rotY, e.shapeRotY, e.health }));
    }
    j["e"] = list;
}

inline bool StatesFromJson(const nlohmann::json& j, int32_t& scene, int32_t& room, std::vector<StateEntry>& out) {
    int64_t s, r;
    if (!j.is_object() || !GetInt(j, "scene", 0, 0x7FFF, s) || !GetInt(j, "room", 0, 127, r)) {
        return false;
    }
    auto it = j.find("e");
    if (it == j.end() || !it->is_array() || it->size() > kMaxStateEntries) {
        return false;
    }
    std::vector<StateEntry> entries;
    for (const auto& item : *it) {
        if (!item.is_array() || (item.size() != 7 && item.size() != 8)) {
            return false;
        }
        for (size_t i = 0; i < item.size(); i++) {
            if (!item[i].is_number()) {
                return false;
            }
        }
        StateEntry e;
        int64_t id = item[0].get<int64_t>();
        int64_t idx = item[1].get<int64_t>();
        double x = item[2].get<double>(), y = item[3].get<double>(), z = item[4].get<double>();
        int64_t rot = item[5].get<int64_t>();
        int64_t srot = item[6].get<int64_t>();
        if (id < 0 || id > 0x7FFF || idx < 0 || idx > 0x7FFF || rot < -32768 || rot > 65535 || srot < -32768 ||
            srot > 65535 || std::fabs(x) > 1e6 || std::fabs(y) > 1e6 || std::fabs(z) > 1e6) {
            return false;
        }
        e.actorId = static_cast<int32_t>(id);
        e.index = static_cast<int32_t>(idx);
        e.x = static_cast<float>(x);
        e.y = static_cast<float>(y);
        e.z = static_cast<float>(z);
        e.rotY = static_cast<int32_t>(rot);
        e.shapeRotY = static_cast<int32_t>(srot);
        if (item.size() == 8) {
            int64_t hp = item[7].get<int64_t>();
            e.health = (hp >= 0 && hp <= 255) ? static_cast<int32_t>(hp) : -1; // anything odd = unknown
        }
        entries.push_back(e);
    }
    scene = static_cast<int32_t>(s);
    room = static_cast<int32_t>(r);
    out = std::move(entries);
    return true;
}

} // namespace Json

// The owner of the enemies of a room is the lowest client id among the players in it (self included).
inline uint32_t PickOwner(uint32_t selfId, const std::vector<uint32_t>& others) {
    uint32_t owner = selfId;
    for (uint32_t id : others) {
        if (id != 0 && (owner == 0 || id < owner)) {
            owner = id;
        }
    }
    return owner;
}

// Sticky owner (so a player can join a fight in progress without taking the enemies over): the owner of a room's enemies
// stays the owner. `fresh` = the other players that have sent us enemy states recently (they are the ones simulating),
// `selfWasOwner` = this device has been simulating the room, `listening` = this device just entered the room and is still
// waiting to hear whether somebody already simulates it.
// Returns 0 = undecided (still listening: behave on our own, claim nothing).
// If several candidates exist (two players claimed at the same moment) the lowest id wins, so everybody agrees.
constexpr int kOwnerListenFrames = 30; // ~1.5 s after entering a room with other players in it
constexpr int kOwnerFreshFrames = 40;  // a state this recent means its sender is simulating the room

inline uint32_t ChooseOwner(uint32_t selfId, bool selfWasOwner, const std::vector<uint32_t>& others,
                            const std::vector<uint32_t>& fresh, bool listening) {
    uint32_t best = 0;
    auto consider = [&](uint32_t id) {
        if (id != 0 && (best == 0 || id < best)) {
            best = id;
        }
    };
    for (uint32_t id : fresh) {
        for (uint32_t other : others) {
            if (id == other) {
                consider(id);
            }
        }
    }
    if (selfWasOwner) {
        consider(selfId);
    }
    if (best != 0) {
        return best;
    }
    if (listening) {
        return 0;
    }
    return PickOwner(selfId, others);
}

// A puppet only ever lowers its life to the owner's (hits are replayed on both copies, so the owner's value is the truth).
inline bool ShouldCatchUpHealth(int32_t localHealth, int32_t ownerHealth) {
    return ownerHealth > 0 && ownerHealth < localHealth;
}

// One frame of following the owner: moves cur toward target. Returns the new value.
inline float StepToward(float cur, float target, float alpha = kPuppetLerp) {
    return cur + (target - cur) * alpha;
}

// Shortest-way step for s16 angles (values are in the 0..65535 / -32768..32767 range of the game's s16).
inline int32_t StepAngle(int32_t cur, int32_t target, float alpha = kPuppetLerp) {
    int32_t diff = static_cast<int16_t>(static_cast<uint16_t>(target) - static_cast<uint16_t>(cur));
    return static_cast<int16_t>(static_cast<int32_t>(cur) + static_cast<int32_t>(std::lround(diff * alpha)));
}

inline bool PuppetShouldSnap(float dx, float dy, float dz) {
    return dx * dx + dy * dy + dz * dz > kPuppetSnapDistance * kPuppetSnapDistance;
}

// MARK: - Enemy targeting (stage 2)

// True when an enemy should chase the remote player instead of the local one.
// The remote one must be clearly closer (bias < 1) so the enemy does not flip-flop between targets.
inline bool PreferRemoteTarget(float distLocalSq, float distRemoteSq, float bias = 0.8f) {
    return distRemoteSq < distLocalSq * bias * bias;
}

// MARK: - World events: scenery, push blocks, torches, bombs, mechanisms

// Rooms (scene, room) where somebody is: the world memory below only lives while its room is occupied, exactly like the
// original game, where a room nobody is in starts over.
using RoomSet = std::set<std::pair<int32_t, int32_t>>;
constexpr int64_t kRoomEmptyGraceMs = 5000; // a player changing rooms is out of both for a moment: do not forget yet

// What a memory entry needs to know to be forgotten with its room.
struct RoomLife {
    int32_t scene = -1;
    int32_t room = -1; // -1 = unknown: never forgotten with the room
    int64_t emptySinceMs = -1;
};

// Returns true when the entry must go: its room has been empty for the whole grace period.
inline bool RoomLifeExpired(RoomLife& life, int64_t nowMs, const RoomSet& occupied, int64_t graceMs) {
    if (life.room < 0) {
        return false;
    }
    if (occupied.count({ life.scene, life.room }) != 0) {
        life.emptySinceMs = -1;
        return false;
    }
    if (life.emptySinceMs < 0) {
        life.emptySinceMs = nowMs;
        return false;
    }
    return nowMs - life.emptySinceMs >= graceMs;
}

// Identity of a piece of scenery / of an object: scene + actor id + where it spawned + its place in the room's actor
// list (index, the same on every device for actors the room creates; -1 for actors created while playing). The place
// alone is not enough (parts of one mechanism can share a spot), the index alone is not either (another room may reuse
// it), so both must agree. The same actor can differ by a unit or two between devices (float rounding): small tolerance.
struct SceneryKey {
    int32_t scene = -1;
    int32_t actorId = -1;
    int32_t x = 0, y = 0, z = 0;
    int32_t index = -1;
};

constexpr int kSceneryTolerance = 3;

inline bool SamePlace(int32_t ax, int32_t ay, int32_t az, int32_t bx, int32_t by, int32_t bz, int tolerance) {
    auto within = [tolerance](int32_t p, int32_t q) { return (p > q ? p - q : q - p) <= tolerance; };
    return within(ax, bx) && within(ay, by) && within(az, bz);
}

inline bool SameIndex(int32_t a, int32_t b) {
    return a < 0 || b < 0 || a == b; // an unknown index (-1) does not tell two actors apart
}

inline bool SceneryMatches(const SceneryKey& a, const SceneryKey& b, int tolerance = kSceneryTolerance) {
    return a.scene == b.scene && a.actorId == b.actorId && SameIndex(a.index, b.index) &&
           SamePlace(a.x, a.y, a.z, b.x, b.y, b.z, tolerance);
}

// What the partners broke, remembered for a while so copies that were not loaded yet (or that a spawner brings back) are
// removed when they appear. Bounded in size, in time, and by the life of the room.
class SceneryMemory {
  public:
    SceneryMemory(int64_t keepMs, size_t capacity) : keepMs(keepMs), capacity(capacity) {}

    bool IsDead(const SceneryKey& key) const {
        for (const Entry& e : entries) {
            if (SceneryMatches(e.key, key)) {
                return true;
            }
        }
        return false;
    }

    void Mark(const SceneryKey& key, int64_t nowMs, int32_t room = -1) {
        if (entries.size() >= capacity) {
            entries.erase(entries.begin());
        }
        Entry e;
        e.key = key;
        e.sinceMs = nowMs;
        e.life.scene = key.scene;
        e.life.room = room;
        entries.push_back(e);
    }

    void Expire(int64_t nowMs) {
        entries.erase(std::remove_if(entries.begin(), entries.end(),
                                     [&](const Entry& e) { return nowMs - e.sinceMs > keepMs; }),
                      entries.end());
    }

    // Forget what belongs to rooms nobody has been in for the grace period.
    void PurgeUnoccupied(int64_t nowMs, const RoomSet& occupied, int64_t graceMs = kRoomEmptyGraceMs) {
        entries.erase(std::remove_if(entries.begin(), entries.end(),
                                     [&](Entry& e) { return RoomLifeExpired(e.life, nowMs, occupied, graceMs); }),
                      entries.end());
    }

    void Clear() {
        entries.clear();
    }
    bool Empty() const {
        return entries.empty();
    }
    size_t Size() const {
        return entries.size();
    }

  private:
    struct Entry {
        SceneryKey key;
        int64_t sinceMs = 0;
        RoomLife life;
    };
    int64_t keepMs;
    size_t capacity;
    std::vector<Entry> entries;
};

// News about a push block (kind 0: it stopped at (a, b, c)) or a torch (kind 1: lit with timer a), identified by where the
// object spawned and its index. Every device keeps what it hears, so the memory never depends on one player staying in
// the room; it is forgotten when its room has been empty for a while (the room starts over, as in the game).
struct ObjectNews {
    int32_t kind = 0;
    int32_t scene = -1;
    int32_t room = -1;
    int32_t index = -1;
    int32_t ix = 0, iy = 0, iz = 0;
    int32_t a = 0, b = 0, c = 0;
    int64_t sinceMs = 0;
    int64_t seq = 0;
    int64_t emptySinceMs = -1;
};

constexpr int kObjectTolerance = 3;

class ObjectNewsStore {
  public:
    ObjectNewsStore(int64_t keepMs, size_t capacity) : keepMs(keepMs), capacity(capacity) {}

    // Returns the sequence number given to the news.
    int64_t Add(ObjectNews news, int64_t nowMs) {
        news.sinceMs = nowMs;
        news.seq = ++lastSeq;
        news.emptySinceMs = -1;
        // a newer news about the same object replaces the older one
        for (size_t i = 0; i < items.size(); i++) {
            if (items[i].kind == news.kind && items[i].scene == news.scene &&
                Near(items[i], news.ix, news.iy, news.iz, news.index)) {
                items.erase(items.begin() + i);
                break;
            }
        }
        if (items.size() >= capacity) {
            items.erase(items.begin());
        }
        items.push_back(news);
        return news.seq;
    }

    const ObjectNews* Latest(int32_t kind, int32_t scene, int32_t ix, int32_t iy, int32_t iz, int32_t index = -1) const {
        const ObjectNews* best = nullptr;
        for (const ObjectNews& n : items) {
            if (n.kind == kind && n.scene == scene && Near(n, ix, iy, iz, index) &&
                (best == nullptr || n.seq > best->seq)) {
                best = &n;
            }
        }
        return best;
    }

    void Expire(int64_t nowMs) {
        items.erase(std::remove_if(items.begin(), items.end(), [&](const ObjectNews& n) { return nowMs - n.sinceMs > keepMs; }),
                    items.end());
    }

    void PurgeUnoccupied(int64_t nowMs, const RoomSet& occupied, int64_t graceMs = kRoomEmptyGraceMs) {
        items.erase(std::remove_if(items.begin(), items.end(),
                                   [&](ObjectNews& n) {
                                       RoomLife life;
                                       life.scene = n.scene;
                                       life.room = n.room;
                                       life.emptySinceMs = n.emptySinceMs;
                                       bool gone = RoomLifeExpired(life, nowMs, occupied, graceMs);
                                       n.emptySinceMs = life.emptySinceMs;
                                       return gone;
                                   }),
                    items.end());
    }

    void Clear() {
        items.clear();
    }
    size_t Size() const {
        return items.size();
    }

  private:
    static bool Near(const ObjectNews& n, int32_t ix, int32_t iy, int32_t iz, int32_t index) {
        return SameIndex(n.index, index) && SamePlace(n.ix, n.iy, n.iz, ix, iy, iz, kObjectTolerance);
    }
    int64_t keepMs;
    size_t capacity;
    int64_t lastSeq = 0;
    std::vector<ObjectNews> items;
};

// A torch lit by a partner: -1 stays -1 (lit for good), a timer loses the 20 game frames per second that went by.
// Returns 0 when nothing is left to light.
inline int32_t TorchTimerAfterDelay(int32_t timer, int64_t elapsedMs) {
    if (timer > 0) {
        timer -= static_cast<int32_t>(elapsedMs / 50);
        return timer > 0 ? timer : 0;
    }
    return timer;
}

// A bomb is announced every time it leaves our Link's hands: seen held, then not held any more. `announced` = the
// partners already know this bomb (they have a copy), so the next release only moves their copy.
struct BombTrack {
    bool heldByUs = false;
    bool announced = false;
};

constexpr int32_t kMinAnnouncedFuse = 8; // a bomb about to blow up would only be a flash for the partner

enum class BombEvent {
    None,
    Grabbed,  // our Link just picked it up (the partners' copies must follow his hand)
    Released, // our Link just let go of it (announce it: new copy, or move theirs)
};

inline BombEvent BombObserve(BombTrack& track, bool heldByUs, int32_t fuseLeft) {
    if (heldByUs) {
        const bool grabbed = !track.heldByUs;
        track.heldByUs = true;
        return grabbed ? BombEvent::Grabbed : BombEvent::None;
    }
    if (track.heldByUs) {
        track.heldByUs = false;
        return fuseLeft >= kMinAnnouncedFuse ? BombEvent::Released : BombEvent::None;
    }
    return BombEvent::None;
}

// Network number of a bomb: the same on every device, made of the creator's client id and a counter. Never 0.
inline uint32_t BombNetId(uint32_t clientId, uint32_t counter) {
    return 0x40000000u | ((clientId & 0x7FFFFu) << 11) | (counter & 0x7FFu);
}

// The fuse a partner's bomb gets here: a few frames went by on the way, never less than a short fuse.
inline int32_t GhostBombFuse(int32_t fuseWhenThrown) {
    return fuseWhenThrown - 3 > 6 ? fuseWhenThrown - 3 : 6;
}

// Mechanisms (platforms, fans, guillotines...) are not synced in the scenes where the game wants them local.
inline bool MotionSceneIsLocal(int32_t scene, int32_t collapseExterior, int32_t collapseInterior) {
    return scene == collapseExterior || scene == collapseInterior;
}

// Which mechanisms the owner sends in a packet: the ones that moved lately, and (every `idleEvery` packets) the ones that
// ever moved, so a mechanism a follower moved on its own is brought back in line.
inline bool SendMechanism(int64_t frame, int64_t movedFrame, int activeFrames, int64_t packetNumber, int idleEvery) {
    if (movedFrame <= -1000) {
        return false; // never seen moving
    }
    if (frame - movedFrame <= activeFrames) {
        return true;
    }
    return idleEvery > 0 && (packetNumber % idleEvery) == 0;
}

// MARK: - Enemies created while playing, mechanisms' phase, held bombs, adopted flags

// Index of the point nearest to (x, y, z) that is within `radius`, or -1.
inline int NearestWithin(const std::vector<std::array<int32_t, 3>>& points, int32_t x, int32_t y, int32_t z,
                         int32_t radius) {
    int best = -1;
    int64_t bestSq = -1;
    const int64_t limit = static_cast<int64_t>(radius) * radius;
    for (size_t i = 0; i < points.size(); i++) {
        const int64_t dx = points[i][0] - x, dy = points[i][1] - y, dz = points[i][2] - z;
        const int64_t sq = dx * dx + dy * dy + dz * dz;
        if (sq <= limit && (best < 0 || sq < bestSq)) {
            best = static_cast<int>(i);
            bestSq = sq;
        }
    }
    return best;
}

constexpr int32_t kRuntimeEnemyRadius = 120; // enemies created while playing drift between devices: look this far

// Defeats of enemies created while playing (they have no key): remembered briefly so the copy we remove is not announced
// back, and so a defeat is not applied twice.
class RuntimeDeadMemory {
  public:
    RuntimeDeadMemory(int64_t keepMs, size_t capacity) : keepMs(keepMs), capacity(capacity) {}

    bool IsDead(int32_t actorId, int32_t x, int32_t y, int32_t z, int32_t radius = kRuntimeEnemyRadius) const {
        for (const Entry& e : entries) {
            if (e.actorId != actorId) {
                continue;
            }
            const int64_t dx = e.x - x, dy = e.y - y, dz = e.z - z;
            if (dx * dx + dy * dy + dz * dz <= static_cast<int64_t>(radius) * radius) {
                return true;
            }
        }
        return false;
    }

    void Mark(int32_t actorId, int32_t x, int32_t y, int32_t z, int64_t nowMs) {
        if (entries.size() >= capacity) {
            entries.erase(entries.begin());
        }
        entries.push_back({ actorId, x, y, z, nowMs });
    }

    void Expire(int64_t nowMs) {
        entries.erase(std::remove_if(entries.begin(), entries.end(),
                                     [&](const Entry& e) { return nowMs - e.sinceMs > keepMs; }),
                      entries.end());
    }

    void Clear() {
        entries.clear();
    }
    size_t Size() const {
        return entries.size();
    }

  private:
    struct Entry {
        int32_t actorId, x, y, z;
        int64_t sinceMs;
    };
    int64_t keepMs;
    size_t capacity;
    std::vector<Entry> entries;
};

// Keeping a mechanism in phase with the owner's copy. Both count the updates the mechanism has had (its "age"). The owner
// says how old its copy is; ours should be about the same (plus the updates that went by while the news travelled): if it
// is behind we run the missing updates, if it is ahead we hold it back for a few frames. Only done for mechanisms that
// the owner sees moving (an idle one may simply not be updating over there).
struct PhasePlan {
    int extra = 0; // updates to run on top of the normal one
    int skip = 0;  // normal updates to skip
};

constexpr int kPhaseLatencyUpdates = 3;
constexpr int kPhaseTolerance = 3;
constexpr int kPhaseMaxStep = 30;

inline PhasePlan PlanPhase(int64_t ownerAge, int64_t localAge, int latency = kPhaseLatencyUpdates,
                           int tolerance = kPhaseTolerance, int maxStep = kPhaseMaxStep) {
    PhasePlan plan;
    const int64_t diff = ownerAge + latency - localAge;
    if (diff > tolerance) {
        plan.extra = static_cast<int>(diff < maxStep ? diff : maxStep);
    } else if (diff < -tolerance) {
        plan.skip = static_cast<int>(-diff < maxStep ? -diff : maxStep);
    }
    return plan;
}

// Who decides where a mechanism is. The player standing on it (he is using it) leads it; otherwise the owner of the room
// does. With two players on it, the lowest client id leads (everybody agrees).
constexpr int kMotionClaimHold = 30; // frames a claim keeps leading after its last packet (1.5 s)

inline bool ClaimWins(uint32_t challenger, uint32_t holder) {
    return challenger < holder;
}

// Should an entry of a WORLD_MOTION packet be taken? `haveFreshClaim`: somebody (freshClaimFrom) is leading it right now.
inline bool AcceptMotionEntry(bool claim, bool fromOwner, bool haveFreshClaim, uint32_t freshClaimFrom, uint32_t from) {
    if (claim) {
        return !haveFreshClaim || freshClaimFrom == from || ClaimWins(from, freshClaimFrom);
    }
    return fromOwner && !haveFreshClaim; // the owner's word does not override somebody who is standing on it
}

// A bomb a partner is carrying: our copy follows their Link until they throw it (or this long, whichever comes first).
constexpr int64_t kBombHoldMaxMs = 12000;

inline bool BombHoldExpired(int64_t sinceMs, int64_t nowMs) {
    return nowMs - sinceMs > kBombHoldMaxMs;
}

inline int CountDroppedFlags32(const int32_t* mine, const int32_t* host, size_t words) {
    int dropped = 0;
    for (size_t i = 0; i < words; i++) {
        uint32_t lost = static_cast<uint32_t>(mine[i]) & ~static_cast<uint32_t>(host[i]);
        while (lost != 0) {
            dropped += lost & 1;
            lost >>= 1;
        }
    }
    return dropped;
}

// Flags our save had that the host's does not: they are dropped when we adopt the host's world (reported to the player).
inline int CountDroppedFlags(const uint16_t* mine, const uint16_t* host, size_t words) {
    int dropped = 0;
    for (size_t i = 0; i < words; i++) {
        uint16_t lost = static_cast<uint16_t>(mine[i] & ~host[i]);
        while (lost != 0) {
            dropped += lost & 1;
            lost = static_cast<uint16_t>(lost >> 1);
        }
    }
    return dropped;
}
} // namespace CoopCore
