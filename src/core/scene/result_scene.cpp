#include "core/scene/result_scene.hpp"
#include "core/scene/menu_scene.hpp"

ResultScene::ResultScene(int leftScore, int rightScore)
    : leftScore(leftScore), rightScore(rightScore) {}
ResultScene::~ResultScene() {}

void ResultScene::Load() {
backgroundTexture = LoadTexture("include/asset/soccer_pitch.png");
}

void ResultScene::Update(float deltaTime) {
    if (IsKeyPressed(KEY_ENTER)) {
        LoadScene(new MenuScene());
    }
}

void ResultScene::Draw() {
   DrawTexturePro(
        backgroundTexture,
        { 0,0, (float)backgroundTexture.width, (float)backgroundTexture.height }, { 0, 0,(float) GetScreenWidth(), (float)GetScreenHeight() },
        {0,0},0.0f,
        WHITE
   );

}