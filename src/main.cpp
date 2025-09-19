#include "raylib/raylib.h"
#include "core/scene/Scene.hpp"
#include "core/scene/MenuScene.hpp"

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

