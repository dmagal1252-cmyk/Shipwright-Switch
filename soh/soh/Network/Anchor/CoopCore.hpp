#pragma once

// CoopCore: game-agnostic pieces of the Anchor co-op layer (enemy damage/defeat sharing).
//
// This header deliberately depends only on the C++ standard library and nlohmann::json so it can be compiled and unit
// tested outside of the game (see tools/coop_core_test.cpp in the soh-coop project). Everything that touches actors,
// colliders or the Anchor connection lives in Coop.cpp.

#include <algorithm>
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
};

// "This enemy was defeated on the sender's device": make the local copy die too.
struct KillEvent {
    ActorKey key;
    bool isBoss = false;
    uint32_t fromClientId = 0;
    int frames = 0; // frames spent trying so far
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

inline void HitToJson(const HitEvent& h, nlohmann::json& j) {
    KeyToJson(h.key, j);
    j["col"] = h.col;
    j["elem"] = h.elem;
    j["dmgFlags"] = h.dmgFlags;
    j["effect"] = h.effect;
    j["damage"] = h.damage;
}

inline bool HitFromJson(const nlohmann::json& j, HitEvent& h) {
    int64_t col, elem, dmgFlags, effect, damage;
    if (!KeyFromJson(j, h.key) || !GetInt(j, "col", 0, 63, col) || !GetInt(j, "elem", 0, 255, elem) ||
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
    j["boss"] = k.isBoss;
}

inline bool KillFromJson(const nlohmann::json& j, KillEvent& k) {
    if (!KeyFromJson(j, k.key)) {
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

// MARK: - Enemy targeting (stage 2)

// True when an enemy should chase the remote player instead of the local one.
// The remote one must be clearly closer (bias < 1) so the enemy does not flip-flop between targets.
inline bool PreferRemoteTarget(float distLocalSq, float distRemoteSq, float bias = 0.8f) {
    return distRemoteSq < distLocalSq * bias * bias;
}

} // namespace CoopCore
