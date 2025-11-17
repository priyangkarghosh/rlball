#include "core/scene/settings_scene.hpp"

const int screenWidth = 1280;
const int screenHeight = 720;
const int settingBoxWidth = screenWidth/2 - 150;
const int settingBoxHeight = screenHeight - 300;

// difficulty button array, 0 = unchecked, 1 = checked
bool SettingsScene::diffStateArray[3]; // medium difficulty by default

// music settings from slider bar
float SettingsScene::volumeRatio;
bool SettingsScene::isLoaded;

// font settings
Font SettingsScene::gameFont;

SettingsScene::SettingsScene() {}

SettingsScene::~SettingsScene() {
    // Destructor should only clean up pointers, Unload() handles textures
    if (returnMainButton) {
        delete returnMainButton;
        returnMainButton = nullptr;
    }
    if (emptyBoxButtonArray[0]) {
        delete emptyBoxButtonArray[0];
        emptyBoxButtonArray[0] = nullptr;
    }
    if (emptyBoxButtonArray[1]) {
        delete emptyBoxButtonArray[1];
        emptyBoxButtonArray[1] = nullptr;
    }
    if (emptyBoxButtonArray[2]) {
        delete emptyBoxButtonArray[2];
        emptyBoxButtonArray[2] = nullptr;
    }
    if (checkedBoxButton) {
        delete checkedBoxButton;
        checkedBoxButton = nullptr;
    }
    if (volumeBar) {
        delete volumeBar;
        volumeBar = nullptr;
    }
}

void SettingsScene::Load() {
    std::cout << "[DEBUG] SettingsScene::Load() started" << std::endl;

    // load font if not previously loaded
    SettingsScene::getGameFont();

    // load background and board
    backgroundTexture = LoadTexture("include/assets/soccer_pitch.png");
    boardTexture = LoadTexture("include/assets/wooden_board.png");

    // load buttons
    returnMainButton = new Button("include/assets/back_button.png", {25, 25}, 0.075);

    // load checkboxes
    float heightDiff = 100;
    for(int i=0; i < sizeof(emptyBoxButtonArray) / sizeof(emptyBoxButtonArray[0]); i++)
        emptyBoxButtonArray[i] = new Button("include/assets/checkbox_empty.png", {settingBoxWidth - 40, 270 + heightDiff * i}, 0.2);
    checkedBoxButton = new Button("include/assets/checkbox_full.png", {0, 0}, 0.2);

    // initialize array if needed
    static bool diffStateArray = SettingsScene::getDiffStateArray();

    // load slider assets
    volumeBar = new SlideBar({screenWidth/2 + 100 + 15, 380}, {settingBoxWidth - 100 - 30, 30}, SettingsScene::getVolumeRatio());
    
    std::cout << "[DEBUG] SettingsScene::Load() completed" << std::endl;
}

void SettingsScene::Unload() {
    std::cout << "[DEBUG] SettingsScene::Unload() started" << std::endl;
    
    // Unload textures FIRST
    if (backgroundTexture.id != 0) {
        UnloadTexture(backgroundTexture);
        backgroundTexture.id = 0;
    }
    if (boardTexture.id != 0) {
        UnloadTexture(boardTexture);
        boardTexture.id = 0;
    }
    
    // Delete UI elements (they will unload their own textures in their destructors)
    if (returnMainButton) {
        delete returnMainButton;
        returnMainButton = nullptr;
    }
    if (emptyBoxButtonArray[0]) {
        delete emptyBoxButtonArray[0];
        emptyBoxButtonArray[0] = nullptr;
    }
    if (emptyBoxButtonArray[1]) {
        delete emptyBoxButtonArray[1];
        emptyBoxButtonArray[1] = nullptr;
    }
    if (emptyBoxButtonArray[2]) {
        delete emptyBoxButtonArray[2];
        emptyBoxButtonArray[2] = nullptr;
    }
    if (checkedBoxButton) {
        delete checkedBoxButton;
        checkedBoxButton = nullptr;
    }
    if (volumeBar) {
        delete volumeBar;
        volumeBar = nullptr;
    }
    
    std::cout << "[DEBUG] SettingsScene::Unload() completed" << std::endl;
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

    if(returnMainButton->isPressed(mousePosition, mousePressed)) {
        std::cout << "[TRACE] Back button pressed – queueing LoadScene(MenuScene)" << std::endl;
        LoadScene(new MenuScene());
        return;
    }
        
    for(int i=0; i < sizeof(emptyBoxButtonArray) / sizeof(emptyBoxButtonArray[0]); i++)
        if(emptyBoxButtonArray[i]->isPressed(mousePosition, mousePressed)) {
            diffStateArray[i] = 1;
            diffStateArray[(i+1)%3] = 0;
            diffStateArray[(i+2)%3] = 0;
        }

    // check if slider is pressed / still being dragged
    if(volumeBar->isPressed(mousePosition, mousePressed) || volumeBar->isReleased(mouseReleased)) {
        volumeBar->updateSlider(mousePosition);
    }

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
    
    returnMainButton->Draw(GetMousePosition());
}

void SettingsScene::createDifficultyBlock() {
    DrawTextEx(SettingsScene::gameFont, "Difficulty", (Vector2){200.0f, 180.0f}, SettingsScene::getGameFontSize() * 70, 4, YELLOW);

    float heightDiff = 100;

    DrawTextEx(SettingsScene::gameFont, "Easy", (Vector2){200.0f, 270.0f}, SettingsScene::getGameFontSize() * 50, 0, YELLOW);
    DrawTextEx(SettingsScene::gameFont, "Medium", (Vector2){200.0f, (float)(270 + heightDiff)}, SettingsScene::getGameFontSize() * 50, 4, YELLOW);
    DrawTextEx(SettingsScene::gameFont, "Hard", (Vector2){200.0f, (float)(270 + heightDiff*2)}, SettingsScene::getGameFontSize() * 50, 4, YELLOW);

    for(int i=0; i < sizeof(emptyBoxButtonArray) / sizeof(emptyBoxButtonArray[0]); i++)
        if (diffStateArray[i]) // found checked box
            checkedBoxButton->setPositionAndDraw({settingBoxWidth - 40, 270 + heightDiff*i});
        else emptyBoxButtonArray[i]->Draw();
}

void SettingsScene::createVolumeBlock() {
    DrawTextEx(SettingsScene::gameFont, "Volume", (Vector2){(float)(screenWidth/2 + 210), 180.0f}, SettingsScene::getGameFontSize() * 70, 4, YELLOW);

    volumeBar->Draw();
    
    float textDigit = SettingsScene::volumeRatio/100 + (SettingsScene::volumeRatio>=10 ? 1 : 0) + 2; // calculate number of characters in text
    DrawTextEx(SettingsScene::getGameFont(), (std::to_string(static_cast<int>(SettingsScene::volumeRatio * 100)) + "%").c_str(), (Vector2){(float)(screenWidth/2 + 280 - textDigit/2 * 20), 300.0f}, SettingsScene::getGameFontSize() * 50, 4, WHITE);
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
        SettingsScene::gameFont = LoadFontEx("include/assets/gameFont.ttf", 1000, 0, 0);
        SettingsScene::isLoaded = true;
    }
    return SettingsScene::volumeRatio;
}

Font SettingsScene::getGameFont() {
    // check if setting scene (& thus music slider) is uninitialized
    if (!SettingsScene::isLoaded)
        SettingsScene::getVolumeRatio(); // get the same variables initialized
    return SettingsScene::gameFont;
}

// font size is 1 by default
float SettingsScene::getGameFontSize() {
    // use divide instead of multiply to scale down resolution (instead of up scaling)
    return (float)(SettingsScene::getGameFont().baseSize / 800);
}