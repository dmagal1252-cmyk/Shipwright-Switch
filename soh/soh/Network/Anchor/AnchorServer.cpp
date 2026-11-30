#include "AnchorServer.h"

#include <spdlog/spdlog.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <chrono>
#include <cstring>
#include <map>
#include <memory>
#include <set>

using json = nlohmann::json;
using Clock = std::chrono::steady_clock;

namespace {

constexpr size_t kMaxPacketSize = 8 * 1024 * 1024;
constexpr size_t kMaxTeamQueue = 512;
constexpr int kMaxConnections = 62;
constexpr auto kHeartbeat = std::chrono::seconds(30);
constexpr auto kInactivityTimeout = std::chrono::minutes(5);

struct Room;
struct Team;
struct Conn;

struct Client {
    uint64_t id = 0;
    Conn* conn = nullptr; // nullptr = offline
    Room* room = nullptr;
    Team* team = nullptr;
    json state = json::object();
    Clock::time_point lastActivity = Clock::now();
};

struct Team {
    std::string id;
    Room* room = nullptr;
    std::vector<uint64_t> clientIdsRequestingState;
    json state = json::object();
    std::vector<std::string> queue;
};

struct Room {
    std::string id;
    std::map<uint64_t, std::unique_ptr<Client>> clients;
    std::map<std::string, std::unique_ptr<Team>> teams;
    json state = json::object();
};

struct Conn {
    TCPsocket sock = nullptr;
    std::string rx;
    Client* client = nullptr;
    bool dead = false;
};

std::string Dump(const json& j) {
    return j.dump(-1, ' ', false, json::error_handler_t::replace);
}

uint64_t GetU64(const json& j, const char* key) {
    if (!j.is_object()) return 0;
    auto it = j.find(key);
    if (it == j.end() || !it->is_number()) return 0;
    if (it->is_number_unsigned()) return it->get<uint64_t>();
    if (it->is_number_integer()) {
        int64_t v = it->get<int64_t>();
        return v < 0 ? 0 : static_cast<uint64_t>(v);
    }
    double d = it->get<double>();
    return d < 0 ? 0 : static_cast<uint64_t>(d);
}

std::string GetStr(const json& j, const char* key) {
    if (!j.is_object()) return "";
    auto it = j.find(key);
    if (it == j.end() || !it->is_string()) return "";
    return it->get<std::string>();
}

bool GetBool(const json& j, const char* key) {
    if (!j.is_object()) return false;
    auto it = j.find(key);
    return it != j.end() && it->is_boolean() && it->get<bool>();
}

// Todo o estado do servidor; usado apenas pela thread do servidor.
struct ServerState {
    std::map<std::string, std::unique_ptr<Room>> rooms;
    std::map<uint64_t, Client*> online;
    std::vector<std::unique_ptr<Conn>> conns;
    std::set<Room*> roomsToBroadcast;
    uint64_t nextClientId = 0;

    // ---- envio ----
    void Disconnect(Client& c, bool announce) {
        if (!c.conn) return;
        c.conn->dead = true;
        c.conn->client = nullptr;
        c.conn = nullptr;
        c.state["online"] = false;
        c.state["isSaveLoaded"] = false;
        online.erase(c.id);
        if (announce && c.room) roomsToBroadcast.insert(c.room);
    }

    void Send(Client& c, const std::string& packet) {
        if (!c.conn || c.conn->dead) return;
        std::string buf = packet;
        buf.push_back('\0');
        int len = static_cast<int>(buf.size());
        if (SDLNet_TCP_Send(c.conn->sock, buf.data(), len) < len) {
            SPDLOG_WARN("[AnchorServer] Falha ao enviar para o cliente {}; desconectando", c.id);
            Disconnect(c, true);
            return;
        }
        c.lastActivity = Clock::now();
    }

    // ---- salas / times ----
    Team* FindOrCreateTeam(Room& room, const std::string& teamId) {
        auto it = room.teams.find(teamId);
        if (it != room.teams.end()) return it->second.get();
        auto team = std::make_unique<Team>();
        team->id = teamId;
        team->room = &room;
        Team* raw = team.get();
        room.teams[teamId] = std::move(team);
        return raw;
    }

    void BroadcastRoom(Room& room, const std::string& packet, uint64_t exceptId) {
        for (auto& [id, c] : room.clients) {
            if (c->id != exceptId) Send(*c, packet);
        }
    }

    void BroadcastTeam(Team& team, const std::string& packet, uint64_t exceptId) {
        for (auto& [id, c] : team.room->clients) {
            if (c->team == &team && c->id != exceptId) Send(*c, packet);
        }
    }

    void EnqueueTeam(Team& team, const std::string& packet) {
        team.queue.push_back(packet);
        if (team.queue.size() > kMaxTeamQueue) {
            size_t dropped = team.queue.size() - kMaxTeamQueue;
            team.queue.erase(team.queue.begin(), team.queue.begin() + dropped);
        }
    }

    void BroadcastAllClientState(Room& room) {
        json all = json::array();
        std::vector<Client*> order;
        for (auto& [id, c] : room.clients) {
            all.push_back(c->state);
            order.push_back(c.get());
        }
        for (size_t i = 0; i < order.size(); i++) {
            Client* target = order[i];
            if (!target->conn) continue;
            json packet = { { "type", "ALL_CLIENT_STATE" }, { "state", all } };
            packet["state"][i]["self"] = true;
            Send(*target, Dump(packet));
        }
    }

    void SendRoomState(Client& c) {
        json packet = { { "type", "UPDATE_ROOM_STATE" }, { "state", c.room->state } };
        Send(c, Dump(packet));
    }

    // ---- handshake ----
    Client* HandleHandshake(Conn& conn, const json& packet) {
        uint64_t clientId = GetU64(packet, "clientId");
        std::string roomId = GetStr(packet, "roomId");

        bool takeover = false;
        if (clientId != 0) {
            auto it = online.find(clientId);
            if (it != online.end()) {
                Client* existing = it->second;
                if (existing->room && existing->room->id == roomId) {
                    takeover = true;
                    SPDLOG_INFO("[AnchorServer] Cliente {} reconectou; fechando sessao antiga", clientId);
                    Disconnect(*existing, false);
                } else {
                    clientId = 0;
                }
            }
        }
        while (!takeover) {
            if (clientId != 0 && online.find(clientId) == online.end()) break;
            clientId = ++nextClientId;
        }

        auto roomIt = rooms.find(roomId);
        if (roomIt == rooms.end()) {
            auto room = std::make_unique<Room>();
            room->id = roomId;
            json rs = packet.contains("roomState") && packet["roomState"].is_object() ? packet["roomState"]
                                                                                      : json::object();
            rs["ownerClientId"] = clientId;
            room->state = rs;
            roomIt = rooms.emplace(roomId, std::move(room)).first;
        }
        Room& room = *roomIt->second;

        json clientState = packet.contains("clientState") && packet["clientState"].is_object()
                               ? packet["clientState"]
                               : json::object();
        Team* team = FindOrCreateTeam(room, GetStr(clientState, "teamId"));
        clientState["clientId"] = clientId;

        Client* client;
        auto cit = room.clients.find(clientId);
        if (cit != room.clients.end()) {
            client = cit->second.get();
        } else {
            auto created = std::make_unique<Client>();
            created->id = clientId;
            created->room = &room;
            client = created.get();
            room.clients[clientId] = std::move(created);
        }
        client->conn = &conn;
        conn.client = client;
        client->state = clientState;
        client->team = team;
        client->lastActivity = Clock::now();
        online[clientId] = client;
        return client;
    }

    // ---- pacotes ----
    void HandlePacket(Client& c, const std::string& raw, const json& packet) {
        c.lastActivity = Clock::now();
        Room& room = *c.room;
        std::string type = GetStr(packet, "type");

        if (type == "UPDATE_CLIENT_STATE") {
            const json empty = json::object();
            const json& st = packet.contains("state") && packet["state"].is_object() ? packet["state"] : empty;
            Team* team = FindOrCreateTeam(room, GetStr(st, "teamId"));
            c.state = st;
            c.state["clientId"] = c.id;
            c.team = team;
        }

        if (packet.contains("targetClientId")) {
            auto it = room.clients.find(GetU64(packet, "targetClientId"));
            if (it != room.clients.end()) Send(*it->second, raw);
            return;
        }

        bool hasTargetTeam = packet.contains("targetTeamId");
        std::string targetTeamId = hasTargetTeam ? GetStr(packet, "targetTeamId") : "";

        if (type == "REQUEST_TEAM_STATE") {
            if (!hasTargetTeam) return;
            Team* team = FindOrCreateTeam(room, targetTeamId);
            bool teamMemberOnline = false;
            for (auto& [id, other] : room.clients) {
                if (other->id != c.id && other->conn && other->team == team && GetBool(other->state, "isSaveLoaded")) {
                    teamMemberOnline = true;
                }
            }
            if (teamMemberOnline) {
                team->clientIdsRequestingState.push_back(c.id);
                BroadcastTeam(*team, raw, GetU64(packet, "clientId"));
                return;
            }
            // Ninguem online no time: devolve o estado salvo e a fila.
            json out = { { "type", "UPDATE_TEAM_STATE" } };
            if (!(team->state.is_object() && team->state.empty())) out["state"] = team->state;
            json withQueue = out;
            withQueue["queue"] = team->queue;
            std::string text = Dump(withQueue);
            if (text.size() > kMaxPacketSize) {
                SPDLOG_WARN("[AnchorServer] Time {}: estado + fila acima do limite; enviando so o estado", team->id);
                out["queue"] = json::array();
                text = Dump(out);
            }
            Send(c, text);
        } else if (type == "UPDATE_TEAM_STATE") {
            if (!hasTargetTeam) return;
            Team* team = FindOrCreateTeam(room, targetTeamId);
            std::vector<uint64_t> requesting = team->clientIdsRequestingState;
            team->state = packet.contains("state") ? packet["state"] : json::object();
            team->queue.clear();
            team->clientIdsRequestingState.clear();
            for (uint64_t id : requesting) {
                auto it = room.clients.find(id);
                if (it != room.clients.end()) Send(*it->second, raw);
            }
        } else if (type == "UPDATE_ROOM_STATE") {
            room.state = packet.contains("state") ? packet["state"] : json::object();
            BroadcastRoom(room, raw, GetU64(packet, "clientId"));
        } else if (hasTargetTeam) {
            Team* team = FindOrCreateTeam(room, targetTeamId);
            if (GetBool(packet, "addToQueue")) EnqueueTeam(*team, raw);
            BroadcastTeam(*team, raw, GetU64(packet, "clientId"));
        } else {
            BroadcastRoom(room, raw, GetU64(packet, "clientId"));
        }
    }

    void HandleRaw(Conn& conn, const std::string& raw) {
        json packet = json::parse(raw, nullptr, false);
        if (packet.is_discarded() || !packet.is_object() || !packet.contains("type")) return;

        try {
            if (!conn.client) {
                if (GetStr(packet, "type") != "HANDSHAKE") return;
                Client* client = HandleHandshake(conn, packet);
                SPDLOG_INFO("[AnchorServer] Cliente {} conectado (sala '{}')", client->id, client->room->id);
                BroadcastAllClientState(*client->room);
                SendRoomState(*client);
            } else {
                HandlePacket(*conn.client, raw, packet);
            }
        } catch (const std::exception& e) {
            SPDLOG_ERROR("[AnchorServer] Erro ao tratar pacote: {}", e.what());
        }
    }

    // ---- manutencao ----
    void Heartbeat() {
        auto now = Clock::now();
        // Send() pode desconectar (e apagar de `online`), entao itera sobre uma copia.
        std::vector<Client*> snapshot;
        for (auto& [id, c] : online) snapshot.push_back(c);
        for (Client* c : snapshot) {
            if (c->conn && now - c->lastActivity > kHeartbeat) Send(*c, R"({"type":"HEARTBEAT","quiet":true})");
        }
    }

    void CleanupRooms() {
        auto now = Clock::now();
        for (auto it = rooms.begin(); it != rooms.end();) {
            Room& room = *it->second;
            bool anyOnline = false;
            Clock::time_point last{};
            for (auto& [id, c] : room.clients) {
                if (c->conn) anyOnline = true;
                if (c->lastActivity > last) last = c->lastActivity;
            }
            if (!anyOnline && now - last > kInactivityTimeout) {
                SPDLOG_INFO("[AnchorServer] Sala '{}' inativa; removendo", room.id);
                roomsToBroadcast.erase(&room);
                it = rooms.erase(it);
            } else {
                ++it;
            }
        }
    }
};

} // namespace

// ---- API publica -------------------------------------------------------------------------

AnchorServer& AnchorServer::Get() {
    static AnchorServer instance;
    return instance;
}

AnchorServer::~AnchorServer() {
    Stop();
}

std::string AnchorServer::GetLastError() const {
    std::lock_guard<std::mutex> lock(errMutex);
    return lastError;
}

bool AnchorServer::Start(uint16_t listenPort) {
    if (running.load()) return true;
    if (worker.joinable()) worker.join();

    IPaddress ip;
    if (SDLNet_ResolveHost(&ip, nullptr, listenPort) == -1) {
        std::lock_guard<std::mutex> lock(errMutex);
        lastError = SDLNet_GetError();
        return false;
    }
    TCPsocket listener = SDLNet_TCP_Open(&ip);
    if (!listener) {
        std::lock_guard<std::mutex> lock(errMutex);
        lastError = SDLNet_GetError();
        SPDLOG_ERROR("[AnchorServer] Nao foi possivel abrir a porta {}: {}", listenPort, lastError);
        return false;
    }
    {
        std::lock_guard<std::mutex> lock(errMutex);
        lastError.clear();
    }
    port = listenPort;
    stopRequested = false;
    running = true;
    worker = std::thread(&AnchorServer::Run, this, listener);
    SPDLOG_INFO("[AnchorServer] Servidor ouvindo na porta {}", listenPort);
    return true;
}

void AnchorServer::Stop() {
    if (!worker.joinable()) return;
    stopRequested = true;
    worker.join();
    running = false;
    onlineCount = 0;
}

void AnchorServer::Run(TCPsocket listener) {
    ServerState st;
    auto lastHeartbeat = Clock::now();

    while (!stopRequested.load()) {
        SDLNet_SocketSet set = SDLNet_AllocSocketSet(kMaxConnections + 2);
        if (!set) {
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
            continue;
        }
        SDLNet_TCP_AddSocket(set, listener);
        for (auto& c : st.conns) SDLNet_TCP_AddSocket(set, c->sock);

        int ready = SDLNet_CheckSockets(set, 50);
        if (ready < 0) {
            SDLNet_FreeSocketSet(set);
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
            continue;
        }

        if (ready > 0) {
            // novas conexoes
            if (SDLNet_SocketReady(listener)) {
                while (TCPsocket s = SDLNet_TCP_Accept(listener)) {
                    if (static_cast<int>(st.conns.size()) >= kMaxConnections) {
                        SDLNet_TCP_Close(s);
                        continue;
                    }
                    auto conn = std::make_unique<Conn>();
                    conn->sock = s;
                    st.conns.push_back(std::move(conn));
                    // o conjunto atual nao inclui o novo socket; ele entra na proxima volta
                }
            }
            // dados dos clientes
            for (auto& c : st.conns) {
                if (c->dead || !SDLNet_SocketReady(c->sock)) continue;
                char buf[4096];
                int len = SDLNet_TCP_Recv(c->sock, buf, sizeof(buf));
                if (len <= 0) {
                    if (c->client) st.Disconnect(*c->client, true);
                    c->dead = true;
                    continue;
                }
                c->rx.append(buf, len);
                if (c->rx.size() > kMaxPacketSize + 1) {
                    SPDLOG_WARN("[AnchorServer] Pacote acima do limite; desconectando");
                    if (c->client) st.Disconnect(*c->client, true);
                    c->dead = true;
                    continue;
                }
                size_t pos;
                while (!c->dead && (pos = c->rx.find('\0')) != std::string::npos) {
                    std::string raw = c->rx.substr(0, pos);
                    c->rx.erase(0, pos + 1);
                    if (!raw.empty()) st.HandleRaw(*c, raw);
                }
            }
        }
        SDLNet_FreeSocketSet(set);

        // fecha conexoes marcadas como mortas
        for (auto it = st.conns.begin(); it != st.conns.end();) {
            if ((*it)->dead) {
                if ((*it)->client) st.Disconnect(*(*it)->client, true);
                SDLNet_TCP_Close((*it)->sock);
                it = st.conns.erase(it);
            } else {
                ++it;
            }
        }
        // anuncia saidas
        if (!st.roomsToBroadcast.empty()) {
            std::set<Room*> rs;
            rs.swap(st.roomsToBroadcast);
            for (Room* r : rs) st.BroadcastAllClientState(*r);
            // BroadcastAllClientState pode marcar novas quedas; elas saem na proxima volta
        }

        auto now = Clock::now();
        if (now - lastHeartbeat >= kHeartbeat) {
            lastHeartbeat = now;
            st.Heartbeat();
            st.CleanupRooms();
        }
        onlineCount = static_cast<int>(st.online.size());
    }

    for (auto& c : st.conns) SDLNet_TCP_Close(c->sock);
    st.conns.clear();
    SDLNet_TCP_Close(listener);
    onlineCount = 0;
    running = false;
    SPDLOG_INFO("[AnchorServer] Servidor parado");
}

std::vector<std::string> AnchorServer::GetLocalAddresses() {
    std::vector<std::string> out;
    IPaddress addrs[16];
    int n = SDLNet_GetLocalAddresses(addrs, 16);
    for (int i = 0; i < n; i++) {
        const uint8_t* b = reinterpret_cast<const uint8_t*>(&addrs[i].host);
        if (b[0] == 127 || (b[0] == 169 && b[1] == 254) || b[0] == 0) continue;
        out.push_back(std::to_string(b[0]) + "." + std::to_string(b[1]) + "." + std::to_string(b[2]) + "." +
                      std::to_string(b[3]));
    }
    return out;
}
