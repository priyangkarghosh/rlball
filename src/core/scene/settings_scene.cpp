#include "core/scene/menu_scene.hpp"
#include "core/scene/settings_scene.hpp"
#include "asset/button.hpp"
#include <iostream>

const int screenWidth = 1280;
const int screenHeight = 720;
const int settingBoxWidth = screenWidth/2 - 150;
const int settingBoxHeight = screenHeight - 300;

// difficulty button array, 0 = unchecked, 1 = checked
bool diffStateArray[3] = {0, 1, 0}; // medium difficulty by default

SettingsScene::SettingsScene() {}

SettingsScene::~SettingsScene() {
    // free memory
    UnloadTexture(backgroundTexture);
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
    if (sliderButton)
        delete sliderButton;
}

void SettingsScene::Load() {
    // load background
    backgroundTexture = LoadTexture("include/asset/soccer_pitch.png");

    // load buttons
    returnMainButton = new Button("include/asset/back_button.png", {25, 25}, 0.075);

    // load checkboxes
    float heightDiff = 100;
    for(int i=0; i < sizeof(emptyBoxButtonArray) / sizeof(emptyBoxButtonArray[0]); i++)
        emptyBoxButtonArray[i] = new Button("include/asset/checkbox_empty.png", {settingBoxWidth - 40, 270 + heightDiff * i}, 0.2);
    checkedBoxButton = new Button("include/asset/checkbox_full.png", {0, 0}, 0.2);

    // // load slider assets
    sliderButton = new Button("include/asset/slide_button.png", {screenWidth/2 + 250, 370}, 0.13);
    sliderTotalLen = settingBoxWidth - 100 - sliderButton->getWidth();
    sliderCurrLen = (sliderButton->getPosition().x + sliderButton->getWidth()/2) - (screenWidth/2 + 100 + sliderButton->getWidth()/2);
}

void SettingsScene::Update(float deltaTime) {
    Vector2 mousePosition = GetMousePosition();
    bool mousePressed = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);

    if(returnMainButton->isPressed(mousePosition, mousePressed)) {
        LoadScene(new MenuScene());
    }
        

    for(int i=0; i < sizeof(emptyBoxButtonArray) / sizeof(emptyBoxButtonArray[0]); i++)
        if(emptyBoxButtonArray[i]->isPressed(mousePosition, mousePressed)) {
            diffStateArray[i] = 1;
            diffStateArray[(i+1)%3] = 0;
            diffStateArray[(i+2)%3] = 0;
        }
}

void SettingsScene::Draw() {
    DrawTexturePro(
        backgroundTexture,
        { 0,0, (float)backgroundTexture.width, (float)backgroundTexture.height }, { 0, 0,(float) GetScreenWidth(), (float)GetScreenHeight() },
        {0,0},0.0f,
        WHITE
   );
    
    createDifficultyBlock();
    createVolumeBlock();
    
    returnMainButton->Draw();
}

void SettingsScene::createDifficultyBlock() {
    DrawRectangle(100, 150, settingBoxWidth, settingBoxHeight, LIGHTGRAY);
    DrawText("Difficulty", 180, 180, 70, GRAY);

    float heightDiff = 100;

    DrawText("Easy", 180, 270, 50, GRAY);
    DrawText("Medium", 180, 270 + heightDiff, 50, GRAY);
    DrawText("Hard", 180, 270 + heightDiff*2, 50, GRAY);

    for(int i=0; i < sizeof(emptyBoxButtonArray) / sizeof(emptyBoxButtonArray[0]); i++)
        if (diffStateArray[i]) // found checked box
            checkedBoxButton->setPositionAndDraw({settingBoxWidth - 40, 270 + heightDiff*i});
        else emptyBoxButtonArray[i]->Draw();
}


void SettingsScene::createVolumeBlock() {
    DrawRectangle(screenWidth/2 + 50, 150, settingBoxWidth, settingBoxHeight, LIGHTGRAY);
    DrawText("Volume", screenWidth/2 + 175, 180, 70, GRAY);

    DrawRectangle(screenWidth/2 + 100, 370, sliderTotalLen + sliderButton->getWidth(), 50, BROWN);
    DrawRectangle(screenWidth/2 + 100 + sliderButton->getWidth()/2, 380, sliderTotalLen, 30, DARKBROWN);
    DrawRectangle(screenWidth/2 + 100 + sliderButton->getWidth()/2, 380, sliderCurrLen, 30, BLUE);

    sliderButton->Draw();
}

bool* SettingsScene::getDiffStateArray() {
    return diffStateArray;
}
