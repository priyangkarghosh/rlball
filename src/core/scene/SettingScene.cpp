#include "core/scene/MenuScene.hpp"
#include "core/scene/SettingScene.hpp"
#include "asset/button.hpp"
#include <iostream>

const int screenWidth = 1280;
const int screenHeight = 720;
const int settingBoxWidth = screenWidth/2 - 150;
const int settingBoxHeight = screenHeight - 300;

// difficulty button array, 0 = unchecked, 1 = checked
bool diffStateArray[3] = {0, 1, 0};

SettingScene::SettingScene() {}

SettingScene::~SettingScene() {
    // delete pointer
    if (returnMainButton)
        delete returnMainButton;
    if (emptyBoxButtonArray[0])
        delete emptyBoxButtonArray[0];
    if (emptyBoxButtonArray[1])
        delete emptyBoxButtonArray[1];
    if (emptyBoxButtonArray[2])
        delete emptyBoxButtonArray[2];
    if (checkedBoxButton)
        delete checkedBoxButton;
}

void SettingScene::Load() {
    returnMainButton = new Button("include/asset/back_button.png", {25, 25}, 0.075);

    float heightDiff = 100;
    for(int i=0; i < sizeof(emptyBoxButtonArray) / sizeof(emptyBoxButtonArray[0]); i++)
        emptyBoxButtonArray[i] = new Button("include/asset/checkbox_empty.png", {settingBoxWidth - 40, 270 + heightDiff * i}, 0.2);
    checkedBoxButton = new Button("include/asset/checkbox_full.png", {0, 0}, 0.2);
}

void SettingScene::Update() {
    Vector2 mousePosition = GetMousePosition();
    bool mousePressed = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);

    if(returnMainButton->isPressed(mousePosition, mousePressed)) {
        std::cout << "fdsasfsdfa\n";
        LoadScene(new MenuScene());
    }
        

    for(int i=0; i < sizeof(emptyBoxButtonArray) / sizeof(emptyBoxButtonArray[0]); i++)
        if(emptyBoxButtonArray[i]->isPressed(mousePosition, mousePressed)) {
            diffStateArray[i] = 1;
            diffStateArray[(i+1)%3] = 0;
            diffStateArray[(i+2)%3] = 0;
        }
}

void SettingScene::Draw() {
    ClearBackground(RAYWHITE);
    
    createDifficultyBlock();
    createVolumeBlock();
    
    returnMainButton->Draw();
}

void SettingScene::createDifficultyBlock() {
    DrawRectangle(100, 150, settingBoxWidth, settingBoxHeight, LIGHTGRAY);
    DrawText("Difficulty", 180, 180, 70, GRAY);

    float heightDiff = 100;

    DrawText("Easy", 180, 270, 50, GRAY);
    DrawText("Medium", 180, 270 + heightDiff, 50, GRAY);
    DrawText("Hard", 180, 270 + heightDiff*2, 50, GRAY);

    if (diffStateArray[0]) { // checked 1st box
        checkedBoxButton->setPositionAndDraw({settingBoxWidth - 40, 270});
        emptyBoxButtonArray[1]->Draw();
        emptyBoxButtonArray[2]->Draw();
    } else { // unchecked 1st box
        emptyBoxButtonArray[0]->Draw();
        if (diffStateArray[1]) {// checked 2nd box
            checkedBoxButton->setPositionAndDraw({settingBoxWidth - 40, 270 + heightDiff});
            emptyBoxButtonArray[2]->Draw();
        } else { // checked 3rd box
            emptyBoxButtonArray[1]->Draw();
            checkedBoxButton->setPositionAndDraw({settingBoxWidth - 40, 270 + heightDiff*2});
        }
    }
    
}

void SettingScene::createVolumeBlock() {
    DrawRectangle(screenWidth/2 + 50, 150, settingBoxWidth, settingBoxHeight, LIGHTGRAY);
    DrawText("Volume", screenWidth/2 + 175, 180, 70, GRAY);
}

bool* SettingScene::getDiffStateArray() {
    return diffStateArray;
}
