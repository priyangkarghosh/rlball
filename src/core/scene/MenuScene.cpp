#include "core/scene/MenuScene.hpp"
#include "core/scene/GameScene.hpp"
#include "core/scene/SettingScene.hpp"

MenuScene::MenuScene() {}
MenuScene::~MenuScene() {}

void MenuScene::Load() {

}

void MenuScene::Update() {
    if (IsKeyPressed(KEY_B)) {
        LoadScene(new GameScene());
    }
    if (IsKeyPressed(KEY_N)) {
        LoadScene(new SettingScene());
    }
}

void MenuScene::Draw() {
    ClearBackground(RAYWHITE);
    DrawText("MENU SCENE", 10, 10, 30, LIGHTGRAY);
    DrawText("click B to start game", 10, 40, 30, LIGHTGRAY);
    DrawText("click N to go to settings", 10, 70, 30, LIGHTGRAY);
}
