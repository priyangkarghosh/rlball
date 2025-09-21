#include "core/scene/menu_scene.hpp"
#include "core/scene/game_scene.hpp"

MenuScene::MenuScene() {}
MenuScene::~MenuScene() {}

void MenuScene::Load() {

}

void MenuScene::Update(float deltaTime) {
    if (IsKeyPressed(KEY_SPACE)) {
        LoadScene(new GameScene());
    }
}

void MenuScene::Draw() {
    ClearBackground(RAYWHITE);
    DrawText("MENU SCENE", 10, 10, 30, LIGHTGRAY);
    DrawText("click space to start game", 10, 40, 30, LIGHTGRAY);
}
