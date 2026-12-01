#include <nlohmann/json.hpp>

#include "soh/Network/Anchor/Anchor.h"
#include "soh/Network/Anchor/Coop.h"

/**
 * PLAYER_HEALTH
 *
 * Co-op shared health: our Link's health changed by `delta` (1/16 heart units, negative = damage). Depending on the
 * room's coopHealthMode (chosen by the host) the other players apply the same change, or just die when `kill` is set.
 * Not stored in the team queue: it only matters at the moment it happens.
 */

void Anchor::SendPacket_PlayerHealth(int32_t delta, bool kill) {
    if (!IsSaveLoaded()) {
        return;
    }

    // The receiver only accepts |delta| <= kMaxHealthDelta (anything bigger is treated as a malformed packet). The game can ask
    // for more (the "kill" damage is -(health + 1), up to -321 with 20 hearts), and a death must never be lost because of it.
    if (delta > CoopCore::kMaxHealthDelta) {
        delta = CoopCore::kMaxHealthDelta;
    } else if (delta < -CoopCore::kMaxHealthDelta) {
        delta = -CoopCore::kMaxHealthDelta;
    }
    if (delta == 0) {
        delta = kill ? -1 : 1; // delta 0 is not valid on the wire either
    }

    nlohmann::json payload;
    payload["type"] = PLAYER_HEALTH;
    payload["targetTeamId"] = CVarGetString(CVAR_REMOTE_ANCHOR("TeamId"), "default");
    CoopCore::Json::HealthToJson(delta, kill, payload);

    SendJsonToRemote(payload);
}

void Anchor::HandlePacket_PlayerHealth(nlohmann::json payload) {
    Coop::HandleRemoteHealth(payload);
}
