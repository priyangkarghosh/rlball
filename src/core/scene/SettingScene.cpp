#include "core/scene/MenuScene.hpp"
#include "core/scene/GameScene.hpp"
#include "core/scene/SettingScene.hpp"

SettingScene::SettingScene() {}
SettingScene::~SettingScene() {}

void SettingScene::Load() {

}

void SettingScene::Update() {
    if (IsKeyPressed(KEY_V)) {
        LoadScene(new MenuScene());
    }
}

void SettingScene::Draw() {
    ClearBackground(RAYWHITE);
    DrawText("SETTING SCENE", 10, 10, 30, LIGHTGRAY);
    DrawText("click V to go back to menu", 10, 40, 30, LIGHTGRAY);
}
