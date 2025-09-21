#include "raylib/raylib.h"
#include "core/scene/scene.hpp"
#include "core/scene/menu_scene.hpp"

const int screenWidth = 1280;
const int screenHeight = 720;

int main() {
    InitWindow(screenWidth, screenHeight, "ELEC376 GAME");
    SetTargetFPS(60);

    Scene::LoadScene(new MenuScene());

    while (!WindowShouldClose()) {
        Scene::currentScene->Update();

        BeginDrawing();
        Scene::currentScene->Draw();
        EndDrawing();
    }

    Scene::currentScene->Unload();
    delete Scene::currentScene;

    CloseWindow(); 
    return 0;
}
