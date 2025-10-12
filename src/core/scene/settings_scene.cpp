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
    UnloadTexture(boardTexture);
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
     if (volumeBar) // slider bar frame and button are deleted in volumeBar destructor
        delete volumeBar;
}

void SettingsScene::Load() {
    // load background and board
    backgroundTexture = LoadTexture("include/asset/soccer_pitch.png");
    boardTexture = LoadTexture("include/asset/wooden_board.png");

    // load buttons
    returnMainButton = new Button("include/asset/back_button.png", {25, 25}, 0.075);

    // load checkboxes
    float heightDiff = 100;
    for(int i=0; i < sizeof(emptyBoxButtonArray) / sizeof(emptyBoxButtonArray[0]); i++)
        emptyBoxButtonArray[i] = new Button("include/asset/checkbox_empty.png", {settingBoxWidth - 40, 270 + heightDiff * i}, 0.2);
    checkedBoxButton = new Button("include/asset/checkbox_full.png", {0, 0}, 0.2);

    // load slider assets
    volumeBar = new SlideBar({screenWidth/2 + 100 + 15, 380}, {settingBoxWidth - 100 - 30, 30});
}

void SettingsScene::Update(float deltaTime) {
    Vector2 mousePosition = GetMousePosition();
    bool mousePressed = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    bool mouseReleased = IsMouseButtonReleased(MOUSE_BUTTON_LEFT);

    // change mouse cursor based on if its hovering over button/slider
    SetMouseCursor(MOUSE_CURSOR_DEFAULT);
    if (returnMainButton->Hovered(mousePosition) || emptyBoxButtonArray[0]->Hovered(mousePosition)
    || emptyBoxButtonArray[1]->Hovered(mousePosition) || emptyBoxButtonArray[2]->Hovered(mousePosition)
    || checkedBoxButton->Hovered(mousePosition) || volumeBar->Hovered(mousePosition)) {
        SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
    }

    if(returnMainButton->isPressed(mousePosition, mousePressed))
        LoadScene(new MenuScene());
        
    for(int i=0; i < sizeof(emptyBoxButtonArray) / sizeof(emptyBoxButtonArray[0]); i++)
        if(emptyBoxButtonArray[i]->isPressed(mousePosition, mousePressed)) {
            diffStateArray[i] = 1;
            diffStateArray[(i+1)%3] = 0;
            diffStateArray[(i+2)%3] = 0;
        }

    // check if slider is pressed / still being dragged
    if(volumeBar->isPressed(mousePosition, mousePressed) || volumeBar->isReleased(mouseReleased)) // and button not released
        volumeBar->updateSlider(mousePosition);
}

void SettingsScene::Draw() {
    DrawTexturePro(
        backgroundTexture,
        {0,0, (float)backgroundTexture.width, (float)backgroundTexture.height }, {0, 0,(float) GetScreenWidth(), (float)GetScreenHeight() },
        {0,0}, 0.0f, WHITE
    );
    
    DrawTexturePro(
        boardTexture,
        {0,0, (float)boardTexture.width, (float)boardTexture.height}, {100, 150,(float) settingBoxWidth, (float) settingBoxHeight},
        {0,0}, 0.0f, WHITE
    );

    DrawTexturePro(
        boardTexture,
        {0,0, (float)boardTexture.width, (float)boardTexture.height}, {screenWidth/2 + 50, 150,(float) settingBoxWidth, (float) settingBoxHeight},
        {0,0}, 0.0f, WHITE
    );
    
    createDifficultyBlock();
    createVolumeBlock();
    
    returnMainButton->Draw();
}

void SettingsScene::createDifficultyBlock() {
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
    DrawText("Volume", screenWidth/2 + 175, 180, 70, GRAY);

    volumeBar->Draw();
}

bool* SettingsScene::getDiffStateArray() {
    return diffStateArray;
}
