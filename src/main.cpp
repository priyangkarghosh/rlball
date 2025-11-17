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

#ifdef _WIN32
  #include <winsock2.h>
  #include <ws2tcpip.h>
  #pragma comment(lib, "ws2_32.lib")
  #define CLOSESOCKET closesocket
#else
  #include <sys/socket.h>
  #include <netinet/in.h>
  #include <arpa/inet.h>
  #include <unistd.h>
  #define CLOSESOCKET close
#endif

#include <iostream>
#include <thread>
#include <chrono>
#include <string>
#include <cmath>

#include "raylib/raylib.h"
#include "core/scene/scene.hpp"
#include "core/scene/menu_scene.hpp"
#include "core/scene/game_scene.hpp"
#include "core/scene/settings_scene.hpp"
#include "environment/env.hpp"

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
static void RunVisualTrainingServer();
static void RunTrainingServer();

// ----------------------------------------
int main(int argc, char** argv) {
    if (argc > 1) {
        if (std::string(argv[1]) == "--vtrain") {
            std::cout << "[INFO] Running in visual training mode." << std::endl;
            RunVisualTrainingServer();
            return 0;
        }

        else if (std::string(argv[1]) == "--train") {
            std::cout << "[INFO] Running in training mode." << std::endl;
            RunTrainingServer();
            return 0;
        }

        else {
            std::cout << "[ERROR] Argument does not exist." << std::endl;
            return 1;
        }
    }
    
    std::cout << "[INFO] Running in interactive game mode." << std::endl;
    RunGame();
    return 0;
}

static void RunGame() {
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, WINDOW_TITLE);
    InitAudioDevice();
    SetTargetFPS(TARGET_FRAMERATE);

    Music gameMusic = LoadMusicStream("include/assets/sound/game_soundtrack.mp3");
    PlayMusicStream(gameMusic);
    
    // initialize timing variables
    float elapsedFixedTime = 0.0f;
    Scene::LoadScene(new MenuScene());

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
    }

    Scene::currentScene->Unload();
    delete Scene::currentScene;
    UnloadMusicStream(gameMusic); // Unload music stream buffers from RAM
    CloseAudioDevice(); // Close audio device (music streaming is automatically stopped)
    CloseWindow();
}

static void RunTrainingServer() {
    Env env(5555);
    if (!env.Init()) return;
    while (true) { env.Update(); }
    env.Close();
}

static void RunVisualTrainingServer() {
    Env env(5555);
    if (!env.Init()) return;

    const int screenWidth = 1280;
    const int screenHeight = 720;
    InitWindow(screenWidth, screenHeight, "Simulation Visualizer");
    //SetTargetFPS(120);

    while (!WindowShouldClose()) {
        BeginDrawing();
        env.Update(true);
        EndDrawing();
    }

    CloseWindow();
    env.Close();
}