#include "core/scene/menu_scene.hpp"
#include <iostream>

MenuScene::MenuScene() {}
MenuScene::~MenuScene() {
    // Unload is called before destructor, so just clean up pointers
    if (PlayButton) {
        delete PlayButton;
        PlayButton = nullptr;
    }
    if (SettingsButton) {
        delete SettingsButton;
        SettingsButton = nullptr;
    }
    if (QuitButton) {
        delete QuitButton;
        QuitButton = nullptr;
    }
}

void GameScene::Load() {
    std::cout << "[DEBUG] Entered GameScene::Load" << std::endl;
    Load(false); // Call the overloaded version with headless=false
}

void MenuScene::Load() {
    std::cout << "[DEBUG] MenuScene::Load() started" << std::endl;
    
    // Load background and logo
    backgroundTexture = LoadTexture("include/assets/soccer_pitch.png");
    LogoTexture = LoadTexture("include/assets/RL_BALL_LOGO.png");

    // OPTION 1: If Button constructor loads its own texture internally
    // Just create buttons with estimated positions and center them manually later
    PlayButton = new Button("include/assets/Play_button.png", 
                           {640.0f - 118.0f, 360.0f - 50.0f}, 1);  // Approx center
    SettingsButton = new Button("include/assets/Setting_button.png", 
                               {640.0f - 115.0f, 360.0f + 50.0f}, 1);
    QuitButton = new Button("include/assets/Exit_button.png", 
                           {640.0f - 116.5f, 360.0f + 150.0f}, 1);

    std::cout << "[DEBUG] MenuScene::Load() completed" << std::endl;
}

void MenuScene::Unload() {
    std::cout << "[DEBUG] MenuScene::Unload() started" << std::endl;
    
    // Unload textures FIRST
    if (backgroundTexture.id != 0) {
        UnloadTexture(backgroundTexture);
        backgroundTexture.id = 0;
    }
    if (LogoTexture.id != 0) {
        UnloadTexture(LogoTexture);
        LogoTexture.id = 0;
    }
    
    // Delete buttons (which should unload their own textures)
    if (PlayButton) {
        delete PlayButton;
        PlayButton = nullptr;
    }
    if (SettingsButton) {
        delete SettingsButton;
        SettingsButton = nullptr;
    }
    if (QuitButton) {
        delete QuitButton;
        QuitButton = nullptr;
    }
    
    std::cout << "[DEBUG] MenuScene::Unload() completed" << std::endl;
}

void MenuScene::Update(float deltaTime) {

    Vector2 mousePoint = GetMousePosition();


    //Check if left mouse button is pressed
    bool mouse = IsMouseButtonPressed(MOUSE_LEFT_BUTTON);

    
    SetMouseCursor(MOUSE_CURSOR_DEFAULT);
    //if button is pressed then load the correct screen
    if (PlayButton->Hovered(mousePoint) || SettingsButton->Hovered(mousePoint) || QuitButton->Hovered(mousePoint)) {
        SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
    }

    if (PlayButton->isPressed(mousePoint, mouse)) {
        std::cout << "[TRACE] Play pressed – queueing LoadScene(GameScene)" << std::endl;
        LoadScene(new GameScene());
        return;
    }

    if (SettingsButton->isPressed(mousePoint, mouse)) {
        std::cout << "[TRACE] Settings pressed – queueing LoadScene(SettingsScene)" << std::endl;
        LoadScene(new SettingsScene());
        return;
    }

    if (QuitButton->isPressed(mousePoint, mouse)) {
        CloseWindow();
    }    
}

void MenuScene::Draw() {
    // Validate textures before drawing
    if (backgroundTexture.id == 0 || LogoTexture.id == 0) {
        std::cout << "[ERROR] MenuScene::Draw() - Invalid textures!" << std::endl;
        return;
    }

    // Draw background and logo 
    DrawTexturePro(
        backgroundTexture,
        { 0,0, (float)backgroundTexture.width, (float)backgroundTexture.height }, 
        { 0, 0,(float) GetScreenWidth(), (float)GetScreenHeight() },
        {0,0},0.0f,
        WHITE
   );

   // Center the title position
   titlePosition.x = (GetScreenWidth()- LogoTexture.width *0.7)/ 2.0f;
   titlePosition.y = (GetScreenHeight()/2.0f - 350.0f);

   //Using ex because stretching is not needed
   DrawTextureEx(LogoTexture, titlePosition, 0.0f, 0.7f, WHITE);

    DrawTextureEx(LogoTexture, titlePosition, 0.0f, 0.7f, WHITE);

    // Draw buttons
    PlayButton->Draw(GetMousePosition());
    SettingsButton->Draw(GetMousePosition());
    QuitButton->Draw(GetMousePosition());

}

