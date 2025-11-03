#include "core/scene/menu_scene.hpp"
#include "core/scene/settings_scene.hpp"
#include "asset/button.hpp"
#include <iostream>

const int screenWidth = 1280;
const int screenHeight = 720;
const int settingBoxWidth = screenWidth/2 - 150;
const int settingBoxHeight = screenHeight - 300;

// difficulty button array, 0 = unchecked, 1 = checked
bool SettingsScene::diffStateArray[3]; // medium difficulty by default

// music settings from slider bar
float SettingsScene::volumeRatio;
bool SettingsScene::isLoaded;

SettingsScene::SettingsScene() {}

SettingsScene::~SettingsScene() {
    // free memory
    UnloadTexture(backgroundTexture);
    UnloadTexture(boardTexture);
    // UnloadMusicStream(titleMusic); // Unload music stream buffers from RAM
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

    // play background music
    // titleMusic = LoadMusicStream("include/sound/title_soundtrack.mp3");
    // PlayMusicStream(titleMusic);

    // load buttons
    returnMainButton = new Button("include/asset/back_button.png", {25, 25}, 0.075);

    // load checkboxes
    float heightDiff = 100;
    for(int i=0; i < sizeof(emptyBoxButtonArray) / sizeof(emptyBoxButtonArray[0]); i++)
        emptyBoxButtonArray[i] = new Button("include/asset/checkbox_empty.png", {settingBoxWidth - 40, 270 + heightDiff * i}, 0.2);
    checkedBoxButton = new Button("include/asset/checkbox_full.png", {0, 0}, 0.2);

    // initialize array if needed
    static bool diffStateArray = SettingsScene::getDiffStateArray();

    // load slider assets
    volumeBar = new SlideBar({screenWidth/2 + 100 + 15, 380}, {settingBoxWidth - 100 - 30, 30}, SettingsScene::getVolumeRatio());
}

void SettingsScene::Update(float deltaTime) {
    // Update music buffer with new stream data
    // SetMusicVolume(titleMusic, 0.7f);
    // UpdateMusicStream(titleMusic);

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
    if(volumeBar->isPressed(mousePosition, mousePressed) || volumeBar->isReleased(mouseReleased)) {
        volumeBar->updateSlider(mousePosition);
    } // and button not released
        

    // update volume ratio
    SettingsScene::volumeRatio = volumeBar->getSliderRatio();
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
    DrawText("Difficulty", 180, 180, 70, YELLOW);

    float heightDiff = 100;

    DrawText("Easy", 180, 270, 50, YELLOW);
    DrawText("Medium", 180, 270 + heightDiff, 50, YELLOW);
    DrawText("Hard", 180, 270 + heightDiff*2, 50, YELLOW);

    for(int i=0; i < sizeof(emptyBoxButtonArray) / sizeof(emptyBoxButtonArray[0]); i++)
        if (diffStateArray[i]) // found checked box
            checkedBoxButton->setPositionAndDraw({settingBoxWidth - 40, 270 + heightDiff*i});
        else emptyBoxButtonArray[i]->Draw();
}


void SettingsScene::createVolumeBlock() {
    DrawText("Volume", screenWidth/2 + 175, 180, 70, YELLOW);

    volumeBar->Draw();
}

bool* SettingsScene::getDiffStateArray() {
    // check if array is uninitialized
    if (SettingsScene::diffStateArray[0] == 0 && SettingsScene::diffStateArray[1] == 0 && SettingsScene::diffStateArray[2] == 0) {
        SettingsScene::diffStateArray[0] = 0;
        SettingsScene::diffStateArray[1] = 1; // medium difficulty by default
        SettingsScene::diffStateArray[2] = 0;
    }
    return SettingsScene::diffStateArray;
}

float SettingsScene::getVolumeRatio() {
    // check if setting scene (& thus music slider) is uninitialized
    if (!SettingsScene::isLoaded) {
        SettingsScene::volumeRatio = 1.0f;
        SettingsScene::isLoaded = true;
    }
    return SettingsScene::volumeRatio;
}
