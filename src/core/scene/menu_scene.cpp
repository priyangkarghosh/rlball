#include "asset/button.hpp"
#include "core/scene/menu_scene.hpp"
#include "core/scene/game_scene.hpp"
#include "core/scene/settings_scene.hpp"
#include <iostream>

MenuScene::MenuScene() {}
MenuScene::~MenuScene() {
    // Free the memory
    UnloadTexture(backgroundTexture);
    UnloadTexture(LogoTexture);
    UnloadTexture(play_button_temp);
    UnloadTexture(settings_button_temp);
    UnloadTexture(exit_button_temp);
    if (PlayButton)
        delete PlayButton;
    if (SettingsButton)
        delete SettingsButton;
    if (QuitButton)
        delete QuitButton;
}

void MenuScene::Load() {
    // Load background and logo
    backgroundTexture = LoadTexture("include/asset/soccer_pitch.png");
    LogoTexture = LoadTexture("include/asset/RL_BALL_LOGO.png");

    //Load temporary buttons to get measurements
    play_button_temp = LoadTexture("include/asset/Play_button.png");
    settings_button_temp = LoadTexture("include/asset/Setting_button.png");
    exit_button_temp = LoadTexture("include/asset/Exit_button.png");

    //Get button widths
    int play_button_width = play_button_temp.width;
    int Settings_button_width = settings_button_temp.width;
    int Exit_button_width = exit_button_temp.width;

   
    // Create buttons and position them in the center of the screen
    PlayButton =  new Button("include/asset/Play_button.png", {(GetScreenWidth()- play_button_width)/2.0f, GetScreenHeight()/2.0f-50 }, 1);
    SettingsButton = new Button("include/asset/Setting_button.png", {(GetScreenWidth()- Settings_button_width)/2.0f, GetScreenHeight()/2.0f + 50}, 1);
    QuitButton =  new Button("include/asset/Exit_button.png", {((GetScreenWidth()- Exit_button_width)/2.0f), (GetScreenHeight()/2.0f+150)}, 1);

    // Unload temporary buttons
    UnloadTexture(play_button_temp);
    UnloadTexture(settings_button_temp);
    UnloadTexture(exit_button_temp);
}

void MenuScene::Update(float deltaTime) {

    Vector2 mousePoint = GetMousePosition();

    // Center the title position
    titlePosition.x = (GetScreenWidth()- LogoTexture.width *0.7)/ 2.0f;
    titlePosition.y = (GetScreenHeight()/2.0f - 350.0f);

    //Check if left mouse button is pressed
    bool mouse = IsMouseButtonPressed(MOUSE_LEFT_BUTTON);

    
    SetMouseCursor(MOUSE_CURSOR_DEFAULT);
    //if button is pressed then load the correct screen
    if (PlayButton->Hovered(mousePoint) || SettingsButton->Hovered(mousePoint) || QuitButton->Hovered(mousePoint)) {
        SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
    }

    

    if (PlayButton->isPressed(mousePoint, mouse)) {
        LoadScene(new GameScene());
    }

    if (SettingsButton->isPressed(mousePoint, mouse)) {
        LoadScene(new SettingsScene());
    }

    if (QuitButton->isPressed(mousePoint, mouse)) {
        CloseWindow();
    }    
}

void MenuScene::Draw() {

   // Draw background and logo 

   //Using pro here to allow image to stretch to fit the screen
   DrawTexturePro(
        backgroundTexture,
        { 0,0, (float)backgroundTexture.width, (float)backgroundTexture.height }, { 0, 0,(float) GetScreenWidth(), (float)GetScreenHeight() },
        {0,0},0.0f,
        WHITE
   );

   //Using ex because stretching is not needed
   DrawTextureEx(LogoTexture, titlePosition, 0.0f, 0.7f, WHITE);


    // Draw buttons
    PlayButton->Draw(GetMousePosition());
    SettingsButton->Draw(GetMousePosition());
    QuitButton->Draw(GetMousePosition());
}
