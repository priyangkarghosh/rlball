#include "core/scene/MenuScene.hpp"
#include "core/scene/SettingScene.hpp"
#include "asset/button.hpp"
#include <iostream>
#include <filesystem>

const int screenWidth = 1280;
const int screenHeight = 720;
const int settingBoxWidth = screenWidth/2 - 150;
const int settingBoxHeight = screenHeight - 300;

SettingScene::SettingScene() {
    returnMainButton = new Button("include/asset/back_button.png", {25, 25}, 0.075);
}

SettingScene::~SettingScene() {
    // Clean up the button
    if (returnMainButton)
        delete returnMainButton;
}

void SettingScene::Load() {
    
}

void SettingScene::Update() {
    if (returnMainButton) {
        Vector2 mousePosition = GetMousePosition();
        bool mousePressed = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);

        if(returnMainButton->isPressed(mousePosition, mousePressed))
            LoadScene(new MenuScene());
    }    
}

void SettingScene::Draw() {
    ClearBackground(RAYWHITE);
    
    DrawRectangle(100, 150, settingBoxWidth, settingBoxHeight, LIGHTGRAY);
    DrawRectangle(screenWidth/2 + 50, 150, settingBoxWidth, settingBoxHeight, LIGHTGRAY);
    
    if (returnMainButton)
        returnMainButton->Draw();
}
