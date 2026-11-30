#include <nlohmann/json.hpp>

#include "soh/Network/Anchor/Anchor.h"
#include "soh/Network/Anchor/Coop.h"

/**
 * PLAYER_BOTTLE
 *
 * Co-op shared bottles: what is inside one of our Link's bottles changed (`from` -> `to`; the empty bottle is the item
 * "bottle"). Fairy used, potion drunk, milk emptied -> to = empty bottle. A fairy / bug / fish caught -> from = empty bottle.
 * The other players apply the same change to one of their bottles, if they have one in that state.
 * Not stored in the team queue: it only matters at the moment it happens.
 */

void Anchor::SendPacket_PlayerBottle(uint8_t from, uint8_t to) {
    if (!IsSaveLoaded() || !roomState.syncItemsAndFlags) {
        return;
    }

    nlohmann::json payload;
    payload["type"] = PLAYER_BOTTLE;
    payload["targetTeamId"] = CVarGetString(CVAR_REMOTE_ANCHOR("TeamId"), "default");
    CoopCore::Json::BottleToJson(from, to, payload);

    SendJsonToRemote(payload);
}

void Anchor::HandlePacket_PlayerBottle(nlohmann::json payload) {
    Coop::HandleRemoteBottle(payload);
}
