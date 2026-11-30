#include <nlohmann/json.hpp>

#include "soh/Network/Anchor/Anchor.h"
#include "soh/Network/Anchor/Coop.h"

/**
 * ACTOR_DEFEATED
 *
 * Co-op: an enemy / boss was defeated on the sender's device. The receiver makes its own copy of that enemy die.
 *
 * Not stored in the team queue: enemies respawn, so a defeat is only meaningful to players currently in the scene.
 */

void Anchor::SendPacket_ActorDefeated(const CoopCore::KillEvent& kill) {
    if (!IsSaveLoaded()) {
        return;
    }

    nlohmann::json payload;
    payload["type"] = ACTOR_DEFEATED;
    payload["targetTeamId"] = CVarGetString(CVAR_REMOTE_ANCHOR("TeamId"), "default");
    CoopCore::Json::KillToJson(kill, payload);

    SendJsonToRemote(payload);
}

void Anchor::HandlePacket_ActorDefeated(nlohmann::json payload) {
    Coop::HandleRemoteDefeated(payload);
}
