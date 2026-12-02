#pragma once

#ifdef __cplusplus

#include "soh/Network/Network.h"
#include "CoopCore.hpp"
#include <libultraship/bridge/consolevariablebridge.h>
#include <ship/window/gui/GuiWindow.h>
#include <spdlog/spdlog.h>
#include <queue>
#include <mutex>

extern "C" {
#include "variables.h"
#include "z64.h"
}

void DummyPlayer_Init(Actor* actor, PlayState* play);
void DummyPlayer_Update(Actor* actor, PlayState* play);
void DummyPlayer_Draw(Actor* actor, PlayState* play);
void DummyPlayer_Destroy(Actor* actor, PlayState* play);

typedef struct {
    uint32_t clientId;
    std::string name;
    Color_RGB8 color;
    std::string clientVersion;
    std::string teamId;
    bool online;
    bool self;
    uint32_t seed;
    bool isSaveLoaded;
    bool isGameComplete;
    bool isWorldHost; // co-op: this device runs the room (its save is the world the others enter)
    s16 sceneNum;
    s8 curRoomNum;
    s32 entranceIndex;

    // Only available in PLAYER_UPDATE packets
    s32 linkAge;
    PosRot posRot;
    Vec3s jointTable[24];
    u8 movementFlags;
    Vec3s prevTransl;
    Vec3s upperLimbRot;
    s8 currentBoots;
    s8 currentShield;
    s8 currentTunic;
    u32 stateFlags1;
    u32 stateFlags2;
    u8 buttonItem0;
    s8 itemAction;
    s8 heldItemAction;
    u8 modelGroup;
    s8 invincibilityTimer;
    f32 unk_85C;
    s16 unk_862;
    s8 actionVar1;
    u8 ocarinaNote;
    f32 ocarinaModulator;
    s8 ocarinaBend;
    s16 health;         // co-op: shown as hearts above the head while the "show hearts" button is held
    s16 healthCapacity;

    // Ptr to the dummy player
    Player* player;
} AnchorClient;

typedef struct {
    uint32_t ownerClientId;
    u8 pvpMode;           // 0 = off, 1 = on, 2 = on with friendly fire
    u8 showLocationsMode; // 0 = none, 1 = team, 2 = all
    u8 teleportMode;      // 0 = off, 1 = team, 2 = all
    u8 syncItemsAndFlags; // 0 = off, 1 = on
    u8 coopHealthMode;    // 0 = independent, 1 = shared damage & healing, 2 = shared death (see CoopCore::HealthMode)
} RoomState;

class Anchor : public Network {
  private:
    uint32_t spawningDummyPlayerForClientId = 0;
    bool shouldRefreshActors = false;
    bool justLoadedSave = false;
    bool isHandlingUpdateTeamState = false;
    bool isProcessingIncomingPacket = false;
    std::queue<nlohmann::json> incomingPacketQueue;
    std::mutex incomingPacketQueueMutex;
    std::queue<nlohmann::json> outgoingPacketQueue;
    std::mutex outgoingPacketQueueMutex;

    nlohmann::json PrepClientState();
    nlohmann::json PrepRoomState();
    void RegisterHooks();
    void RegisterCoopHooks();
    void RefreshClientActors();
    void SetDummyPlayerClientId(const Actor* actor, uint32_t clientId);

    void HandlePacket_ActorState(nlohmann::json payload);
    void HandlePacket_PlayerHealth(nlohmann::json payload);
    void HandlePacket_PlayerBottle(nlohmann::json payload);
    void HandlePacket_ActorDamage(nlohmann::json payload);
    void HandlePacket_ActorDefeated(nlohmann::json payload);
    void HandlePacket_SceneryBreak(nlohmann::json payload);
    void HandlePacket_BombSpawn(nlohmann::json payload);
    void HandlePacket_WorldObject(nlohmann::json payload);
    void HandlePacket_WorldMotion(nlohmann::json payload);
    void HandlePacket_BossPhase(nlohmann::json payload);
    void HandlePacket_AllClientState(nlohmann::json payload);
    void HandlePacket_ConsumeAdultTradeItem(nlohmann::json payload);
    void HandlePacket_DamagePlayer(nlohmann::json payload);
    void HandlePacket_DisableAnchor(nlohmann::json payload);
    void HandlePacket_EntranceDiscovered(nlohmann::json payload);
    void HandlePacket_GameComplete(nlohmann::json payload);
    void HandlePacket_GiveItem(nlohmann::json payload);
    void HandlePacket_OcarinaSfx(nlohmann::json payload);
    void HandlePacket_PlayerSfx(nlohmann::json payload);
    void HandlePacket_PlayerUpdate(nlohmann::json payload);
    void HandlePacket_RequestTeamState(nlohmann::json payload);
    void HandlePacket_RequestTeleport(nlohmann::json payload);
    void HandlePacket_ServerMessage(nlohmann::json payload);
    void HandlePacket_SetCheckStatus(nlohmann::json payload);
    void HandlePacket_SetFlag(nlohmann::json payload);
    void HandlePacket_TeleportTo(nlohmann::json payload);
    void HandlePacket_UnsetFlag(nlohmann::json payload);
    void HandlePacket_UpdateBeansCount(nlohmann::json payload);
    void HandlePacket_UpdateClientState(nlohmann::json payload);
    void HandlePacket_UpdateDungeonItems(nlohmann::json payload);
    void HandlePacket_UpdateRoomState(nlohmann::json payload);
    void HandlePacket_UpdateTeamState(nlohmann::json payload);

  public:
    uint32_t ownClientId;
#ifdef OVERRIDE_ANCHOR_CLIENT_VERSION
    inline static const std::string clientVersion = OVERRIDE_ANCHOR_CLIENT_VERSION;
#else
    inline static const std::string clientVersion = (char*)gGitCommitHash;
#endif

    // Packet types //
    inline static const std::string ACTOR_DAMAGE = "ACTOR_DAMAGE";       // co-op: a hit on an enemy / boss
    inline static const std::string ACTOR_DEFEATED = "ACTOR_DEFEATED";   // co-op: an enemy / boss was defeated
    inline static const std::string SCENERY_BREAK = "SCENERY_BREAK";     // co-op: grass / pot / rock / crate broken
    inline static const std::string BOSS_PHASE = "BOSS_PHASE";           // co-op: which phase (action) the owner's boss is in
    inline static const std::string WORLD_MOTION = "WORLD_MOTION";       // co-op: where the owner's moving / spinning mechanisms are
    inline static const std::string WORLD_OBJECT = "WORLD_OBJECT";       // co-op: a push block settled / a torch was lit
    inline static const std::string BOMB_SPAWN = "BOMB_SPAWN";           // co-op: a bomb / bombchu was thrown or placed
    inline static const std::string ACTOR_STATE = "ACTOR_STATE";         // co-op: where the owner's enemies are
    inline static const std::string PLAYER_HEALTH = "PLAYER_HEALTH";     // co-op: a change of Link's health (shared health)
    inline static const std::string PLAYER_BOTTLE = "PLAYER_BOTTLE";     // co-op: a bottle's contents changed (shared bottles)
    inline static const std::string ALL_CLIENT_STATE = "ALL_CLIENT_STATE";
    inline static const std::string DAMAGE_PLAYER = "DAMAGE_PLAYER";
    inline static const std::string DISABLE_ANCHOR = "DISABLE_ANCHOR";
    inline static const std::string ENTRANCE_DISCOVERED = "ENTRANCE_DISCOVERED";
    inline static const std::string GAME_COMPLETE = "GAME_COMPLETE";
    inline static const std::string GIVE_ITEM = "GIVE_ITEM";
    inline static const std::string HANDSHAKE = "HANDSHAKE";
    inline static const std::string OCARINA_SFX = "OCARINA_SFX";
    inline static const std::string PLAYER_SFX = "PLAYER_SFX";
    inline static const std::string PLAYER_UPDATE = "PLAYER_UPDATE";
    inline static const std::string REQUEST_TEAM_STATE = "REQUEST_TEAM_STATE";
    inline static const std::string REQUEST_TELEPORT = "REQUEST_TELEPORT";
    inline static const std::string SERVER_MESSAGE = "SERVER_MESSAGE";
    inline static const std::string SET_CHECK_STATUS = "SET_CHECK_STATUS";
    inline static const std::string SET_FLAG = "SET_FLAG";
    inline static const std::string TELEPORT_TO = "TELEPORT_TO";
    inline static const std::string UNSET_FLAG = "UNSET_FLAG";
    inline static const std::string UPDATE_BEANS_COUNT = "UPDATE_BEANS_COUNT";
    inline static const std::string UPDATE_CLIENT_STATE = "UPDATE_CLIENT_STATE";
    inline static const std::string UPDATE_DUNGEON_ITEMS = "UPDATE_DUNGEON_ITEMS";
    inline static const std::string UPDATE_ROOM_STATE = "UPDATE_ROOM_STATE";
    inline static const std::string UPDATE_TEAM_STATE = "UPDATE_TEAM_STATE";

    static Anchor* Instance;
    std::map<uint32_t, AnchorClient> clients;
    RoomState roomState;

    void Enable();
    void Disable();
    void OnIncomingJson(nlohmann::json payload);
    void OnConnected();
    void OnDisconnected();
    void ProcessOutgoingPackets();
    void DrawMenu();
    void ProcessIncomingPacketQueue();
    void SendJsonToRemote(nlohmann::json packet);
    bool IsSaveLoaded();
    bool IsWorldHost();       // co-op: this device hosts the room (its world is the team's world)
    bool IsWorldGuest();      // co-op: another device hosts the room and is online: we adopt its world
    bool CanTeleportTo(uint32_t clientId);
    uint32_t GetDummyPlayerClientId(const Actor* actor);

    void SendPacket_PlayerHealth(int32_t delta, bool kill);
    void SendPacket_PlayerBottle(uint8_t from, uint8_t to);
    void SendPacket_ActorState(int32_t scene, int32_t room, const std::vector<CoopCore::StateEntry>& entries);
    void SendPacket_ActorDamage(const CoopCore::HitEvent& hit);
    void SendPacket_ActorDefeated(const CoopCore::KillEvent& kill);
    void SendPacket_SceneryBreak(int32_t scene, int32_t room, int32_t actorId, int32_t index, int32_t x, int32_t y,
                                 int32_t z, uint32_t dmg);
    void SendPacket_WorldObject(int32_t kind, int32_t scene, int32_t room, int32_t actorId, int32_t index, int32_t ix,
                                int32_t iy, int32_t iz, int32_t a, int32_t b, int32_t c);
    void SendPacket_WorldMotion(int32_t scene, int32_t room, const nlohmann::json& entries);
    // timer / animX100: where the boss is in its phase (optional, -1 = not sent); a copy forced into the phase starts there
    void SendPacket_BossPhase(int32_t scene, int32_t room, int32_t actorId, int32_t index, int32_t action, int32_t health,
                              int32_t timer = -1, int32_t animX100 = -1);
    void SendPacket_BombSpawn(int32_t scene, int32_t actorId, int32_t x, int32_t y, int32_t z, int32_t rotY,
                              int32_t speedX100, int32_t velYX100, int32_t timer, uint32_t netId, int mode);
    void SendPacket_ClearTeamState(std::string teamId);
    void SendPacket_DamagePlayer(u32 clientId, u8 damageEffect, u8 damage);
    void SendPacket_EntranceDiscovered(u16 entranceIndex);
    void SendPacket_GameComplete();
    void SendPacket_GiveItem(u16 modId, s16 getItemId);
    void SendPacket_Handshake();
    void SendPacket_OcarinaSfx(uint8_t note, float modulator, int8_t bend);
    void SendPacket_PlayerSfx(u16 sfxId);
    void SendPacket_PlayerUpdate();
    void SendPacket_RequestTeamState();
    void SendPacket_RequestTeleport(u32 clientId);
    void SendPacket_SetCheckStatus(RandomizerCheck rc);
    void SendPacket_SetFlag(s16 sceneNum, s16 flagType, s16 flag);
    void SendPacket_TeleportTo(u32 clientId);
    void SendPacket_UnsetFlag(s16 sceneNum, s16 flagType, s16 flag);
    void SendPacket_UpdateBeansCount();
    void SendPacket_UpdateClientState();
    void SendPacket_UpdateDungeonItems();
    void SendPacket_UpdateRoomState();
    void SendPacket_UpdateTeamState();
};

typedef enum {
    // Starting at 5 to continue from the last value in the PlayerDamageResponseType enum
    DUMMY_PLAYER_HIT_RESPONSE_STUN = 5,
    DUMMY_PLAYER_HIT_RESPONSE_FIRE,
    DUMMY_PLAYER_HIT_RESPONSE_NORMAL,
} DummyPlayerDamageResponseType;

class AnchorRoomWindow : public Ship::GuiWindow {
  public:
    using GuiWindow::GuiWindow;

    void InitElement() override{};
    void DrawElement() override;
    void Draw() override;
    void UpdateElement() override{};
};

#endif // __cplusplus
