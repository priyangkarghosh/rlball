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
static int RunGame();
static int RunVisualTrainingServer();
static int RunTrainingServer();

// ----------------------------------------
int main(int argc, char** argv) {
    if (argc > 1) {
        if (std::string(argv[1]) == "--vtrain") {
            std::cout << "[INFO] Running in visual training mode." << std::endl;
            return RunVisualTrainingServer();
        }

        else if (std::string(argv[1]) == "--train") {
            std::cout << "[INFO] Running in training mode." << std::endl;
            return RunTrainingServer();
        }

        else {
            std::cout << "[ERROR] Argument does not exist." << std::endl;
            return 1;
        }
    }
    
    std::cout << "[INFO] Running in interactive game mode." << std::endl;
    return RunGame();
}

static int RunGame() {
    // initialize window
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, WINDOW_TITLE);
    InitAudioDevice();
    SetTargetFPS(TARGET_FRAMERATE);

    // draw simple loading frame
    BeginDrawing();
    ClearBackground(BLACK);
    const char* loadingText = "Loading...";
    int textWidth = MeasureText(loadingText, 40);
    DrawText(loadingText, SCREEN_WIDTH / 2 - textWidth / 2, SCREEN_HEIGHT / 2 - 20, 40, WHITE);
    EndDrawing();

    // init python
    Py_Initialize();
    if (!Py_IsInitialized()) {
        std::cerr << "Failed to initialize Python!" << std::endl;
        return 1;
    }

    // add current directory to python path
    PyRun_SimpleString("import sys");
    PyRun_SimpleString("sys.path.append('.')");

    // load the inference module
    std::cout << "Loading inference module..." << std::endl;
    PyObject* pEvalModule = PyImport_ImportModule("eval");
    if (pEvalModule == nullptr) {
        PyErr_Print();
        std::cerr << "Failed to load eval.py!" << std::endl;
        std::cerr << "Make sure eval.py, rlsoc.zip, and vec_normalize.pkl are in the build directory." << std::endl;
        Py_Finalize();
        return 1;
    }

    std::cout << "Inference module loaded successfully!" << std::endl;

    // verify the run_inference function exists
    PyObject* pInferenceFunc = PyObject_GetAttrString(pEvalModule, "run_inference");
    if (pInferenceFunc == nullptr || !PyCallable_Check(pInferenceFunc)) {
        PyErr_Print();
        std::cerr << "run_inference function not found in eval.py!" << std::endl;
        Py_XDECREF(pInferenceFunc);
        Py_DECREF(pEvalModule);
        Py_Finalize();
        return 1;
    }
    std::cout << "Inference function ready!" << std::endl;

    // clean up references
    Py_DECREF(pInferenceFunc);
    Py_DECREF(pEvalModule);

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

    Py_Finalize(); // close python
    UnloadFont(SettingsScene::getGameFont());
    UnloadMusicStream(gameMusic); // Unload music stream buffers from RAM
    CloseAudioDevice(); // Close audio device (music streaming is automatically stopped)
    CloseWindow();
    return 0;
}

static int RunTrainingServer() {
    Env env(5555);
    if (!env.Init()) return 1;
    while (true) { env.Update(); }
    env.Close();
    return 0;
}

static int RunVisualTrainingServer() {
    Env env(5555);
    if (!env.Init()) return 1;

    const int screenWidth = 1280;
    const int screenHeight = 720;
    InitWindow(screenWidth, screenHeight, "Simulation Visualizer");

    while (!WindowShouldClose()) {
        BeginDrawing();
        env.Update(true);
        EndDrawing();
    }

    CloseWindow();
    env.Close();
    return 0;
}