#include "core/scene/GameScene.hpp"
#include "core/scene/MenuScene.hpp"

GameScene::GameScene() {}
GameScene::~GameScene() {}

void GameScene::Load() {

}

void GameScene::Update() {
    if (IsKeyPressed(KEY_SPACE)) {
        LoadScene(new MenuScene());
    }
}

void GameScene::Draw() {
    ClearBackground(RAYWHITE);
    DrawText("GAME SCENE", 10, 10, 30, LIGHTGRAY);
    DrawText("click space to go back to menu", 10, 40, 30, LIGHTGRAY);
}
