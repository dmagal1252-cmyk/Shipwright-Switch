#pragma once

#ifdef __cplusplus

#include <SDL2/SDL_net.h>
#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

// Servidor Anchor embutido: porta em C++ do anchor-server (Go, protocolo identico).
// Permite que qualquer aparelho que rode o jogo (PC, Android, Switch) hospede a sala, sem o
// programa separado. Todo o estado vive na thread do servidor; a interface so le contadores.
class AnchorServer {
  public:
    static AnchorServer& Get();
    ~AnchorServer();

    // Abre a porta TCP e inicia a thread. Retorna false (e preenche GetLastError) se a porta nao abrir.
    bool Start(uint16_t port);
    void Stop();

    bool IsRunning() const {
        return running.load();
    }
    uint16_t GetPort() const {
        return port;
    }
    int GetOnlineCount() const {
        return onlineCount.load();
    }
    std::string GetLastError() const;
    // Enderecos IPv4 da rede local (sem 127.x e 169.254.x). Pode voltar vazio em algumas plataformas.
    static std::vector<std::string> GetLocalAddresses();

  private:
    AnchorServer() = default;
    void Run(TCPsocket listener);

    std::thread worker;
    std::atomic<bool> running{ false };
    std::atomic<bool> stopRequested{ false };
    std::atomic<int> onlineCount{ 0 };
    uint16_t port = 0;
    mutable std::mutex errMutex;
    std::string lastError;
};

#endif // __cplusplus
