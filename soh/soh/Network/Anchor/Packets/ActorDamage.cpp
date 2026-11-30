#include <nlohmann/json.hpp>

#include "soh/Network/Anchor/Anchor.h"
#include "soh/Network/Anchor/Coop.h"

/**
 * ACTOR_DAMAGE
 *
 * Co-op: the local player hit an enemy / boss. The receiver replays the same hit on its own copy of that enemy.
 * Identification of the enemy and the hit itself are described in CoopCore.hpp (HitEvent).
 *
 * Not stored in the team queue (addToQueue is deliberately absent): a hit only matters at the moment it happens.
 */

void Anchor::SendPacket_ActorDamage(const CoopCore::HitEvent& hit) {
    if (!IsSaveLoaded()) {
        return;
    }

    nlohmann::json payload;
    payload["type"] = ACTOR_DAMAGE;
    payload["targetTeamId"] = CVarGetString(CVAR_REMOTE_ANCHOR("TeamId"), "default");
    CoopCore::Json::HitToJson(hit, payload);

    SendJsonToRemote(payload);
}

void Anchor::HandlePacket_ActorDamage(nlohmann::json payload) {
    Coop::HandleRemoteDamage(payload);
}
