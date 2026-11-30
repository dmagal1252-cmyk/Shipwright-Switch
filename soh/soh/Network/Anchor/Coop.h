#pragma once

#ifdef __cplusplus

#include <cstdint>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "CoopCore.hpp"

/**
 * Co-op combat layer on top of Anchor.
 *
 * Every device keeps simulating its own copy of the world, so instead of syncing enemy state we sync *events*:
 *  - a hit that a player lands on an enemy is replayed on the partner's copy of that enemy (ACTOR_DAMAGE)
 *  - an enemy's defeat makes the partner's copy die as well (ACTOR_DEFEATED)
 *  - (optional, stage 2) enemies may chase the partner's Link too
 *
 * Everything in here runs on the game thread (packets are handed over through Anchor's incoming queue).
 */
namespace Coop {

// Clears all pending events and bookkeeping (connection lost / Anchor disabled).
void Reset();

bool ShareEnabled();     // CVar: share enemy damage & defeat
bool TargetingEnabled(); // enemies may target the remote player (CVar, or implied by position sync)
bool SyncPositionsEnabled(); // CVar: one device simulates each enemy, the others follow its position
bool SyncBossPositionsEnabled(); // CVar: same, for bosses

// Engine hooks, registered by Anchor::RegisterCoopHooks
void OnLocalDamage(void* collider, void* info, float damage);
void OnCollisionStage(int32_t stage);
void OnLocalDefeat(void* actor);
void OnSceneSpawnActors();
void OnActorUpdated(void* actor);
void* EnemyTargetOverride(void* enemyActor, void* localPlayerActor);

// Incoming packets (game thread)
void HandleRemoteState(const nlohmann::json& payload);
void HandleRemoteDamage(const nlohmann::json& payload);
void HandleRemoteDefeated(const nlohmann::json& payload);

// Diagnostics for the Anchor menu
const CoopCore::Stats& GetStats();
std::vector<std::string> GetLogLines();

} // namespace Coop

#endif // __cplusplus
