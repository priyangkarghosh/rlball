#include "core/scene/MenuScene.hpp"
#include "core/scene/GameScene.hpp"

MenuScene::MenuScene() {}
MenuScene::~MenuScene() {}

void MenuScene::Load() {

}

void MenuScene::Update() {
    if (IsKeyPressed(KEY_SPACE)) {
        LoadScene(new GameScene());
    }
}

void MenuScene::Draw() {
    ClearBackground(RAYWHITE);
    DrawText("MENU SCENE", 10, 10, 30, LIGHTGRAY);
    DrawText("click space to start game", 10, 40, 30, LIGHTGRAY);
}
