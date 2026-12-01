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

void Anchor::SendPacket_SceneryBreak(int32_t scene, int32_t room, int32_t actorId, int32_t x, int32_t y, int32_t z) {
    if (!IsSaveLoaded()) {
        return;
    }

    nlohmann::json payload;
    payload["type"] = SCENERY_BREAK;
    payload["targetTeamId"] = CVarGetString(CVAR_REMOTE_ANCHOR("TeamId"), "default");
    payload["scene"] = scene;
    payload["room"] = room;
    payload["actorId"] = actorId;
    payload["x"] = x;
    payload["y"] = y;
    payload["z"] = z;

    SendJsonToRemote(payload);
}

void Anchor::HandlePacket_SceneryBreak(nlohmann::json payload) {
    Coop::HandleRemoteScenery(payload);
}

void Anchor::SendPacket_BombSpawn(int32_t scene, int32_t actorId, int32_t x, int32_t y, int32_t z, int32_t rotY,
                                  int32_t speedX100, int32_t velYX100, int32_t timer) {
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

    SendJsonToRemote(payload);
}

void Anchor::HandlePacket_BombSpawn(nlohmann::json payload) {
    Coop::HandleRemoteBomb(payload);
}
