#include "raylib/raylib.h"
#include "core/scene/scene.hpp"
#include "core/scene/menu_scene.hpp"
#include "core/scene/settings_scene.hpp"

// Window configuration
constexpr int SCREEN_WIDTH = 1280;
constexpr int SCREEN_HEIGHT = 720;
constexpr char WINDOW_TITLE[] = "ELEC376 GAME";

// Frame rate configuration
constexpr int TARGET_FRAMERATE = 60;
constexpr int TARGET_FIXED_FRAMERATE = 30;
constexpr float FIXED_DELTA_TIME = 1.0f / static_cast<float>(TARGET_FIXED_FRAMERATE);

int main() {
    // initialize window and graphics
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, WINDOW_TITLE);
    InitAudioDevice();
    SetTargetFPS(TARGET_FRAMERATE);

    Music gameMusic = LoadMusicStream("include/sound/game_soundtrack.mp3");
    PlayMusicStream(gameMusic);
    
    // initialize timing variables
    float elapsedFixedTime = 0.0f;
    
    // load initial scene
    Scene::LoadScene(new MenuScene());
    
    // main game loop
    while (!WindowShouldClose()) {
        const float deltaTime = GetFrameTime();
        
        // update
        Scene::currentScene->Update(deltaTime);
        
        // fixed update
        elapsedFixedTime += deltaTime;
        while (elapsedFixedTime >= FIXED_DELTA_TIME) {
            elapsedFixedTime -= FIXED_DELTA_TIME;
            Scene::currentScene->FixedUpdate(FIXED_DELTA_TIME);
        }
        
        // render frame
        BeginDrawing();
        Scene::currentScene->Draw();
        EndDrawing();

        // Update music buffer with new stream data
        SetMusicVolume(gameMusic, SettingsScene::getVolumeRatio());
        UpdateMusicStream(gameMusic);
    }
    
    // cleanup
    Scene::currentScene->Unload();
    delete Scene::currentScene;
    UnloadMusicStream(gameMusic); // Unload music stream buffers from RAM
    CloseAudioDevice(); // Close audio device (music streaming is automatically stopped)
    CloseWindow();
    
    return 0;
}