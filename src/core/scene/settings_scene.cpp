#include "core/scene/menu_scene.hpp"
#include "core/scene/settings_scene.hpp"
#include "asset/button.hpp"
#include <iostream>

const int screenWidth = 1280;
const int screenHeight = 720;
const int settingBoxWidth = screenWidth/2 - 150;
const int settingBoxHeight = screenHeight - 300;

// difficulty button array, 0 = unchecked, 1 = checked
bool diffStateArray[3] = {0, 1, 0};

SettingsScene::SettingsScene() {
    returnMainButton = new Button("include/asset/back_button.png", {25, 25}, 0.075);
    emptyBoxButton1 = new Button("include/asset/checkbox_empty.png", {0, 0}, 0.2);
    emptyBoxButton2 = new Button("include/asset/checkbox_empty.png", {0, 0}, 0.2);
    checkedBoxButton = new Button("include/asset/checkbox_full.png", {0, 0}, 0.2);
}

SettingsScene::~SettingsScene() {
    // delete pointer
    if (returnMainButton)
        delete returnMainButton;
    if (emptyBoxButton1)
        delete emptyBoxButton1;
    if (emptyBoxButton2)
        delete emptyBoxButton2;
    if (checkedBoxButton)
        delete checkedBoxButton;
}

void SettingsScene::Load() {
    // check if any buttons are null pointers
    if (!returnMainButton || !emptyBoxButton1 || !emptyBoxButton2 || !checkedBoxButton) {
        std::cout << "button is nullptr" << std::endl;
        return;
    }
}

void SettingsScene::Update(float deltaTime) {
    Vector2 mousePosition = GetMousePosition();
    bool mousePressed = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);

    if(returnMainButton->isPressed(mousePosition, mousePressed))
        LoadScene(new MenuScene());
}

void SettingsScene::Draw() {
    ClearBackground(RAYWHITE);
    
    createDifficultyBlock();
    createVolumeBlock();
    
    returnMainButton->Draw();
}

void SettingsScene::createDifficultyBlock() {
    DrawRectangle(100, 150, settingBoxWidth, settingBoxHeight, LIGHTGRAY);
    DrawText("Difficulty", 180, 180, 70, GRAY);

    float heightDiff = 100;
    if (diffStateArray[0] == 1) { // checked 1st box
        checkedBoxButton->setPositionAndDraw({settingBoxWidth - 50, 270});
        emptyBoxButton1->setPositionAndDraw({settingBoxWidth - 50, 270 + heightDiff});
        emptyBoxButton2->setPositionAndDraw({settingBoxWidth - 50, 270 + heightDiff*2});
    } else { // unchecked 1st box
        emptyBoxButton1->setPositionAndDraw({settingBoxWidth - 50, 270});
        if (diffStateArray[1] == 1) {// checked 2nd box
            checkedBoxButton->setPositionAndDraw({settingBoxWidth - 50, 270 + heightDiff});
            emptyBoxButton2->setPositionAndDraw({settingBoxWidth - 50, 270 + heightDiff*2});
        } else { // checked 3rd box
            emptyBoxButton2->setPositionAndDraw({settingBoxWidth - 50, 270 + heightDiff});
            checkedBoxButton->setPositionAndDraw({settingBoxWidth - 50, 270 + heightDiff*2});
        }
    }
    
}


void SettingsScene::createVolumeBlock() {
    DrawRectangle(screenWidth/2 + 50, 150, settingBoxWidth, settingBoxHeight, LIGHTGRAY);
    DrawText("Volume", screenWidth/2 + 175, 180, 70, GRAY);
}
