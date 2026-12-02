#include <nlohmann/json.hpp>

#include "soh/Network/Anchor/Anchor.h"
#include "soh/Network/Anchor/Coop.h"

/**
 * SCENERY_BREAK / BOMB_SPAWN
 *
 * Co-op world events, not stored in the team queue (they only matter to the players who are in the scene right now):
 *  - SCENERY_BREAK: a grass tuft, pot, rock, crate... broke on the sender's device; the receiver breaks its copy too.
 *  - BOMB_SPAWN: the sender threw / placed a bomb or bombchu; the receiver gets the same bomb at the same place with
 *    the same fuse left, so both explosions (and what they break: walls, enemies, scenery) happen on both screens.
 */

void Anchor::SendPacket_SceneryBreak(int32_t scene, int32_t room, int32_t actorId, int32_t index, int32_t x, int32_t y,
                                     int32_t z, uint32_t dmg) {
    if (!IsSaveLoaded()) {
        return;
    }

    nlohmann::json payload;
    payload["type"] = SCENERY_BREAK;
    payload["targetTeamId"] = CVarGetString(CVAR_REMOTE_ANCHOR("TeamId"), "default");
    payload["scene"] = scene;
    payload["room"] = room;
    payload["actorId"] = actorId;
    payload["index"] = index;
    payload["dmg"] = dmg; // damage type of the hit that broke it (0 = unknown)
    payload["x"] = x;
    payload["y"] = y;
    payload["z"] = z;

    SendJsonToRemote(payload);
}

void Anchor::HandlePacket_SceneryBreak(nlohmann::json payload) {
    Coop::HandleRemoteScenery(payload);
}

void Anchor::SendPacket_BombSpawn(int32_t scene, int32_t actorId, int32_t x, int32_t y, int32_t z, int32_t rotY,
                                  int32_t speedX100, int32_t velYX100, int32_t timer, uint32_t netId, int mode) {
    if (!IsSaveLoaded()) {
        return;
    }

    nlohmann::json payload;
    payload["type"] = BOMB_SPAWN;
    payload["targetTeamId"] = CVarGetString(CVAR_REMOTE_ANCHOR("TeamId"), "default");
    payload["scene"] = scene;
    payload["actorId"] = actorId;
    payload["x"] = x;
    payload["y"] = y;
    payload["z"] = z;
    payload["rotY"] = rotY;
    payload["speed"] = speedX100;
    payload["velY"] = velYX100;
    payload["timer"] = timer;
    payload["netId"] = netId;
    payload["move"] = mode; // 0 = new bomb, 1 = thrown again (move our copy), 2 = picked up (our copy follows his hand)

    SendJsonToRemote(payload);
}

void Anchor::HandlePacket_BombSpawn(nlohmann::json payload) {
    Coop::HandleRemoteBomb(payload);
}

/**
 * WORLD_OBJECT (kind 0 = push block settled at a new place, kind 1 = torch lit)
 *
 * The object is identified by its scene, actor id, index in the room's actor list and the place where it spawned (ix,
 * iy, iz); `room` is the room it belongs to (the memory of it ends when nobody is in that room). For a push block a, b, c
 * is the place where it stopped; for a torch a is its light timer (-1 = lit for good).
 */
void Anchor::SendPacket_WorldObject(int32_t kind, int32_t scene, int32_t room, int32_t actorId, int32_t index,
                                    int32_t ix, int32_t iy, int32_t iz, int32_t a, int32_t b, int32_t c) {
    if (!IsSaveLoaded()) {
        return;
    }

    nlohmann::json payload;
    payload["type"] = WORLD_OBJECT;
    payload["targetTeamId"] = CVarGetString(CVAR_REMOTE_ANCHOR("TeamId"), "default");
    payload["kind"] = kind;
    payload["scene"] = scene;
    payload["room"] = room;
    payload["actorId"] = actorId;
    payload["index"] = index;
    payload["ix"] = ix;
    payload["iy"] = iy;
    payload["iz"] = iz;
    payload["a"] = a;
    payload["b"] = b;
    payload["c"] = c;

    SendJsonToRemote(payload);
}

void Anchor::HandlePacket_WorldObject(nlohmann::json payload) {
    Coop::HandleRemoteObject(payload);
}

/**
 * WORLD_MOTION
 *
 * The device that owns a room (same election as the enemies) sends, about 5 times per second, where the room's moving or
 * spinning mechanisms are (platforms, lifts, fans, rollers, guillotines, spiked logs...). The other devices keep running
 * their own copy but are pulled to those places. Entries: [actorId, ix, iy, iz, x, y, z, rotX, rotY, rotZ, shapeX,
 * shapeY, shapeZ, index] where (ix, iy, iz) is where the mechanism spawned and index its place in the room's actor list
 * (together its identity).
 */
void Anchor::SendPacket_WorldMotion(int32_t scene, int32_t room, const nlohmann::json& entries) {
    if (!IsSaveLoaded()) {
        return;
    }

    nlohmann::json payload;
    payload["type"] = WORLD_MOTION;
    payload["targetTeamId"] = CVarGetString(CVAR_REMOTE_ANCHOR("TeamId"), "default");
    payload["quiet"] = true; // sent many times per second, keep it out of the debug log
    payload["scene"] = scene;
    payload["room"] = room;
    payload["e"] = entries;

    SendJsonToRemote(payload);
}

void Anchor::HandlePacket_WorldMotion(nlohmann::json payload) {
    Coop::HandleRemoteMotion(payload);
}

/**
 * BOSS_PHASE
 *
 * The owner of a boss room says which phase (position of its actionFunc in the boss's action list, see BossActions.inc) the
 * boss is in and its life. Sent when the phase changes and every ~2 s. The others compare it with their own copy.
 */
void Anchor::SendPacket_BossPhase(int32_t scene, int32_t room, int32_t actorId, int32_t index, int32_t action,
                                  int32_t health, int32_t timer, int32_t animX100) {
    if (!IsSaveLoaded()) {
        return;
    }

    nlohmann::json payload;
    payload["type"] = BOSS_PHASE;
    payload["targetTeamId"] = CVarGetString(CVAR_REMOTE_ANCHOR("TeamId"), "default");
    payload["quiet"] = true;
    payload["scene"] = scene;
    payload["room"] = room;
    payload["actorId"] = actorId;
    payload["index"] = index;
    payload["action"] = action;
    payload["health"] = health;
    if (timer >= 0) {
        payload["timer"] = timer;
    }
    if (animX100 >= 0) {
        payload["anim"] = animX100;
    }

    SendJsonToRemote(payload);
}

void Anchor::HandlePacket_BossPhase(nlohmann::json payload) {
    Coop::HandleRemoteBossPhase(payload);
}
