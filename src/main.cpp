#define WIN32_LEAN_AND_MEAN
#define NOGDI
#define NOMINMAX
#define NODRAWTEXT
#define NOUSER
#define NOKERNEL
#define NOCOMM
#define NOSERVICE
#define NOHELP
#define NOMCX
#define NOWINRES
#define NOWINOFFSETS
#define NOWINMESSAGES
#define NOWINSTYLES
#define NOMSG
#define NOPROFILER
#define NOMETAFILE
#define NOICONS
#define NOKEYSTATES
#define NORASTEROPS

// --- Winsock BEFORE raylib ---
#ifdef _WIN32
  #include <winsock2.h>
  #include <ws2tcpip.h>
  #pragma comment(lib, "ws2_32.lib")
  #define CLOSESOCKET closesocket
  extern "C" {
        __declspec(dllexport) unsigned long NvOptimusEnablement = 0x00000001;
        __declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;
    }
#else
  #include <sys/socket.h>
  #include <netinet/in.h>
  #include <arpa/inet.h>
  #include <unistd.h>
  #define CLOSESOCKET close
#endif

#include <nlohmann/json.hpp>
#include <iostream>
#include <thread>
#include <chrono>
#include <string>
#include <cmath>
using json = nlohmann::json;

// --- include raylib AFTER network headers ---
#include "raylib/raylib.h"
#include "core/scene/scene.hpp"
#include "core/scene/menu_scene.hpp"
#include "core/scene/game_scene.hpp"
#include "core/scene/settings_scene.hpp"

// ----------------------------------------
// Config
// ----------------------------------------
constexpr int SCREEN_WIDTH = 1280;
constexpr int SCREEN_HEIGHT = 720;
constexpr char WINDOW_TITLE[] = "ELEC376 GAME";

constexpr int TARGET_FRAMERATE = 60;
constexpr int TARGET_FIXED_FRAMERATE = 30;
constexpr float FIXED_DELTA_TIME = 1.0f / static_cast<float>(TARGET_FIXED_FRAMERATE);

// ----------------------------------------
static void RunGame();
static void RunTrainingServer();

// ----------------------------------------
int main(int argc, char** argv) {
    if (argc > 1 && std::string(argv[1]) == "--train") {
        std::cout << "[INFO] Running in PPO training mode (headless server)." << std::endl;
        RunTrainingServer();
        return 0;
    }
    std::cout << "[INFO] Running in interactive game mode." << std::endl;
    RunGame();
    return 0;
}

// =====================================================================
// Interactive play mode (unchanged behavior)
// =====================================================================
static void RunGame() {
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, WINDOW_TITLE);
    InitAudioDevice();
    SetTargetFPS(TARGET_FRAMERATE);

    Music gameMusic = LoadMusicStream("include/assets/sound/game_soundtrack.mp3");
    PlayMusicStream(gameMusic);

    // initialize timing variables
    float elapsedFixedTime = 0.0f;
    Scene::LoadScene(new MenuScene());
    Scene::ProcessSceneChange();

    while (!WindowShouldClose()) {
        const float deltaTime = GetFrameTime();

        Scene::currentScene->Update(deltaTime);
        
        elapsedFixedTime += deltaTime;
        while (elapsedFixedTime >= FIXED_DELTA_TIME) {
            elapsedFixedTime -= FIXED_DELTA_TIME;
            Scene::currentScene->FixedUpdate(FIXED_DELTA_TIME);
        }

        BeginDrawing();
        Scene::currentScene->Draw();
        EndDrawing();

        // Update music buffer with new stream data
        SetMusicVolume(gameMusic, SettingsScene::getVolumeRatio());
        UpdateMusicStream(gameMusic);

        Scene::ProcessSceneChange();
    }

    Scene::currentScene->Unload();
    delete Scene::currentScene;
    UnloadFont(SettingsScene::getGameFont());
    UnloadMusicStream(gameMusic); // Unload music stream buffers from RAM
    CloseAudioDevice(); // Close audio device (music streaming is automatically stopped)
    CloseWindow();
}

// =====================================================================
// Headless PPO server (no Raylib/Box2D/Scene deps at all)
// Implements a tiny env with the same obs/reward/done contract
// =====================================================================

// Simple headless environment to train against (keeps it deterministic & fast)
struct SimpleEnv {
    // Grid-ish world: ~128x72 scaled to floats
    float agent_x = 12.0f, agent_y = 6.0f;
    float ball_x  = 12.8f, ball_y  = 7.2f;
    int   timer   = 10 * 60; // 10s at 60Hz

    void reset() {
        agent_x = 12.0f; agent_y = 6.0f;
        ball_x  = 12.8f; ball_y  = 7.2f;
        timer   = 10 * 60;
    }

    // Action space: 0..17 like your Agent::NumActions() (drive×steer×boost)
    void step_action(int action_index) {
        // decode: drive {-1,0,1}, steer {-1,0,1}, boost {0,1}
        int driveIdx = action_index / 6;
        int rem      = action_index % 6;
        int steerIdx = rem / 2;
        int boostIdx = rem % 2;

        int driveDisc = driveIdx - 1; // -1,0,1
        int steerDisc = steerIdx - 1; // -1,0,1
        bool boost    = (boostIdx == 1);

        float speed = 0.1f + (boost ? 0.05f : 0.0f);

        // super-simple kinematics just to move toward steer axis
        agent_x += speed * (float)driveDisc;
        agent_y += 0.08f * (float)steerDisc;

        // clamp to a reasonable area
        agent_x = std::fmax(0.0f, std::fmin(agent_x, 25.6f));
        agent_y = std::fmax(0.0f, std::fmin(agent_y, 14.4f));

        // tiny random jiggle to ball (optional)
        ball_x += 0.00f; ball_y += 0.00f;

        timer = std::max(0, timer - 1);
    }

    float reward() const {
        // negative distance to ball (encourage approach)
        float dx = agent_x - ball_x;
        float dy = agent_y - ball_y;
        float dist = std::sqrt(dx*dx + dy*dy);
        return -dist;
    }

    bool done() const {
        return timer <= 0;
    }
};

struct HeadlessEnv {
    std::unique_ptr<GameScene> scene;
    const float fixedDeltaTime = 1.0f / TARGET_FIXED_FRAMERATE;
    int repeat = 8;

    HeadlessEnv() {
        Scene::currentScene = nullptr;
        scene = std::make_unique<GameScene>();
        scene->Load(true); // <-- headless self-play mode
    }

    void reset() {
        scene->ResetEpisode();
        scene->agentA->OnEpisodeBegin();
        scene->agentB->OnEpisodeBegin();
    }

    void step_actions(int a1, int a2) {
        scene->agentA->SetActionByIndex(a1);
        scene->agentB->SetActionByIndex(a2);
        for (int i = 0; i < repeat; ++i)
            scene->FixedUpdate(fixedDeltaTime);
    }

    std::vector<float> get_obs(int agent_id) const {
        auto o = scene->GetObservation(agent_id);
        return { o.agent_x, o.agent_y, o.player_x, o.player_y, o.ball_x, o.ball_y };
    }

    float get_reward(int agent_id) const {
        // symmetrical or inverse depending on training goal
        return scene->ComputeReward(agent_id);
    }

    bool done() const { return scene->GetTimer() <= 0; }
};

static void RunTrainingServer() {
#ifdef _WIN32
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2,2), &wsaData) != 0) {
        std::cerr << "[ERROR] WSAStartup failed\n";
        return;
    }
#endif

#ifdef _WIN32
    SOCKET server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == INVALID_SOCKET) {
        std::cerr << "[ERROR] socket() failed\n";
        WSACleanup();
        return;
    }
#else
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("[ERROR] socket");
        return;
    }
#endif

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(5555);
#ifdef _WIN32
    addr.sin_addr.s_addr = inet_addr("127.0.0.1");
#else
    addr.sin_addr.s_addr = INADDR_ANY;
#endif

    int yes = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, (char*)&yes, sizeof(yes));

    if (
    #ifdef _WIN32
        bind(server_fd, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR
    #else
        bind(server_fd, (sockaddr*)&addr, sizeof(addr)) < 0
    #endif
    ) {
        std::cerr << "[ERROR] bind() failed\n";
        CLOSESOCKET(server_fd);
    #ifdef _WIN32
        WSACleanup();
    #endif
        return;
    }

    listen(server_fd, 1);
    std::cout << "[INFO] Waiting for PPO client on port 5555..." << std::endl;

#ifdef _WIN32
    SOCKET client = accept(server_fd, nullptr, nullptr);
    if (client == INVALID_SOCKET) {
        std::cerr << "[ERROR] accept() failed\n";
        CLOSESOCKET(server_fd);
        WSACleanup();
        return;
    }
#else
    int client = accept(server_fd, nullptr, nullptr);
    if (client < 0) {
        perror("[ERROR] accept");
        CLOSESOCKET(server_fd);
        return;
    }
#endif

    std::cout << "[INFO] PPO client connected." << std::endl;

    // QoL: disable Nagle, add a recv timeout
#ifdef _WIN32
    { int flag = 1; setsockopt(client, IPPROTO_TCP, TCP_NODELAY, (const char*)&flag, sizeof(flag)); DWORD to=5000; setsockopt(client,SOL_SOCKET,SO_RCVTIMEO,(const char*)&to,sizeof(to)); }
#else
    { int flag = 1; setsockopt(client, IPPROTO_TCP, TCP_NODELAY, &flag, sizeof(flag)); timeval tv{5,0}; setsockopt(client,SOL_SOCKET,SO_RCVTIMEO,&tv,sizeof(tv)); }
#endif

    // ---- Headless env (no Raylib, no Box2D) ----
    HeadlessEnv env;
    std::cout << "[DEBUG] HeadlessEnv ready" << std::endl;

    char buffer[4096];
    std::string carry;

    while (true) {
        int bytes =
        #ifdef _WIN32
            recv(client, buffer, (int)sizeof(buffer)-1, 0);
        #else
            recv(client, buffer, sizeof(buffer)-1, 0);
        #endif

        if (bytes == 0) {
            std::cerr << "[WARN] Peer closed the connection" << std::endl;
            break;
        }
        if (bytes < 0) {
        #ifdef _WIN32
            int err = WSAGetLastError();
            if (err == WSAETIMEDOUT) continue;
            std::cerr << "[WARN] recv error: " << err << std::endl;
        #else
            // timeout or error
        #endif
            continue;
        }

        buffer[bytes] = '\0';
        carry.append(buffer, buffer + bytes);

        // process per-line JSON
        for (;;) {
            size_t pos = carry.find('\n');
            if (pos == std::string::npos) break;
            std::string line = carry.substr(0, pos);
            carry.erase(0, pos + 1);
            if (line.empty()) continue;

            json resp;
            try {
                json req = json::parse(line);
                std::string cmd = req.value("cmd", "");

                if (cmd == "reset") {
                    env.reset();
                    resp = {
                        {"obsA", env.get_obs(0)},
                        {"obsB", env.get_obs(1)}
                    };
                } else if (cmd == "step") {
                    int a1 = req.value("actionA", 0);
                    int a2 = req.value("actionB", 0);
                    env.step_actions(a1, a2);
                    resp = {
                        {"obsA", env.get_obs(0)},
                        {"obsB", env.get_obs(1)},
                        {"rewardA", env.get_reward(0)},
                        {"rewardB", env.get_reward(1)},
                        {"done", env.done()}
                    };
                } else if (cmd == "observe") {
                    resp = {
                        {"obsA", env.get_obs(0)},
                        {"obsB", env.get_obs(1)}
                    };
                } else {
                    resp = {{"error", "unknown_cmd"}};
                }
            } catch (const std::exception& e) {
                resp = {{"error", std::string("json_exception: ") + e.what()}};
            }

            std::string out = resp.dump();
            out.push_back('\n');
        #ifdef _WIN32
            send(client, out.c_str(), (int)out.size(), 0);
        #else
            send(client, out.c_str(), out.size(), 0);
        #endif
        }
    }

    std::cout << "[INFO] PPO training server closing..." << std::endl;
    CLOSESOCKET(client);
    CLOSESOCKET(server_fd);
#ifdef _WIN32
    WSACleanup();
#endif
}
