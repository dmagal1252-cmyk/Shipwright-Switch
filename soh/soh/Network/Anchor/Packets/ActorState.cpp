#include <nlohmann/json.hpp>

#include "soh/Network/Anchor/Anchor.h"
#include "soh/Network/Anchor/Coop.h"

/**
 * ACTOR_STATE
 *
 * Co-op: the device that simulates the enemies of a room (the "owner": lowest client id in the room) sends where its
 * enemies and bosses are, 10 times per second, in a single packet. The other devices keep their own copy of each
 * enemy running but follow this position. Not stored in the team queue: only the latest state matters.
 */

void Anchor::SendPacket_ActorState(int32_t scene, int32_t room, const std::vector<CoopCore::StateEntry>& entries) {
    if (!IsSaveLoaded()) {
        return;
    }

    nlohmann::json payload;
    payload["type"] = ACTOR_STATE;
    payload["targetTeamId"] = CVarGetString(CVAR_REMOTE_ANCHOR("TeamId"), "default");
    payload["quiet"] = true; // sent 10 times per second, keep it out of the debug log
    CoopCore::Json::StatesToJson(scene, room, entries, payload);

    SendJsonToRemote(payload);
}

void Anchor::HandlePacket_ActorState(nlohmann::json payload) {
    Coop::HandleRemoteState(payload);
}
