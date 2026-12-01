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

// Defaults of this build for settings the player never touched (D-pad item slots, assignable shields/tunics/boots).
// Called once at startup; a value the player already chose (even 0) is never changed.
void ApplyFirstRunDefaults();

// True when a player with this Link age lives in the same "time" as this device. Players of different ages are different
// instances of the world: they are hidden from each other and share no combat / enemy positions.
bool SameInstance(int32_t otherLinkAge);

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
void OnLocalHealthChange(int16_t amount);
void OnWorldActorKilled(void* actor);  // Actor_Kill: scenery (grass, pots, rocks, crates) that broke by itself
void OnWorldActorSpawned(void* actor); // an actor was spawned: scenery that the team already broke does not come back
void OnWorldShouldActorUpdate(void* actor, bool* should); // mechanisms: keep in phase with the owner's
bool ShareWaterEnabled();            // the water level of the Water Temple is shared (needs the shared world)
void NoteRemoteCause(const char* what); // the probe: something a partner did has just arrived
bool PlayerBusyForWorldEvent();      // our Link is talking / in a cutscene / dead / locked on an enemy
// Guest save protection: while the world of the host is adopted, the save file on disk is not written (the host's world is
// only in memory); closing the game gives the player's own save back. CommitGuestWorld() keeps the adopted world once.
void BeginGuestSession(int fileNum);
void NoteGuestDroppedFlags(int count); // how many flags of the player's save are not in the host's world
int GuestDroppedFlags();
void EndGuestSession();
bool GuestSessionActive();
int GuestSkippedSaves();
bool ShouldSkipSaveWrite(int fileNum); // called by the save manager (any thread)
void CommitGuestWorld();
bool ShareWorldEnabled(); // the shared world (scenery, bombs, mechanisms, water level, elevator) is on
void OnWorldSceneInit();               // a scene is loading: forget which room the world bookkeeping refers to
void HandleRemoteScenery(const nlohmann::json& payload);
void HandleRemoteBomb(const nlohmann::json& payload);
void HandleRemoteObject(const nlohmann::json& payload); // push block moved / torch lit
void HandleRemoteBossPhase(const nlohmann::json& payload); // the owner's boss changed phase
void HandleRemoteMotion(const nlohmann::json& payload); // owner's moving / spinning mechanisms
void OnFrame(); // once per frame: bottle contents and healing that the game does not report by itself
void DrawPartnerHearts(); // end of the world drawing: partners' hearts while the "show hearts" button is held
void* EnemyTargetOverride(void* enemyActor, void* localPlayerActor);

// Shared bottles: the game handed an item to our Link / a partner's GIVE_ITEM for an empty bottle arrived.
bool OnItemReceived(bool isEmptyBottle, bool fromPartner); // true = duplicate bottle taken back, do not announce it
bool OnPartnerBottleGrant();                               // true = ignore it, we got the same bottle ourselves
// Save backup: a copy of the save file in Save\backup-coop, made once per connection and save file, before a partner's
// items / flags can be written into it. The connect-time request is carried out on the game thread (OnFrame).
void BackupSave(int fileNum);
void RequestBackupOnConnect();
void ResyncBottles();
// Quest flags safety net: a hooked flag was set / cleared (keeps the snapshot in step), or the flags were changed on
// purpose (team state): forget what the snapshot knew.
void NoteFlagSet(int flagType, int flag);
void NoteFlagCleared(int flagType, int flag);
void ResyncFlags(); // after something changed the inventory on purpose (team state, partner's item)

// Incoming packets (game thread)
void HandleRemoteState(const nlohmann::json& payload);
void HandleRemoteHealth(const nlohmann::json& payload);
void HandleRemoteBottle(const nlohmann::json& payload);
void HandleRemoteDamage(const nlohmann::json& payload);
void HandleRemoteDefeated(const nlohmann::json& payload);

// Diagnostics for the Anchor menu
const CoopCore::Stats& GetStats();
std::vector<std::string> GetLogLines();

} // namespace Coop

#endif // __cplusplus
