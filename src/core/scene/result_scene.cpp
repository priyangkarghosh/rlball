#include "core/scene/result_scene.hpp"
#include "core/scene/menu_scene.hpp"
#include "core/scene/game_scene.hpp"

//Constructor to load scores
ResultScene::ResultScene(int leftScore, int rightScore)
    : leftScore(leftScore), rightScore(rightScore) {}

//Destructor to unload textures and reset button pointers
ResultScene::~ResultScene() {
    UnloadTexture(backgroundTexture);
    UnloadTexture(winTexture);
    if(retryButton) {
        retryButton.reset();
    }
    if (homeButton) {
        homeButton.reset();
    }
}

void ResultScene::Load() {
    //Load textures including the background, and only load the appropriate texture for win/loss/draw
    backgroundTexture = LoadTexture("include/assets/soccer_pitch.png");
    if (leftScore > rightScore) {
        winTexture = LoadTexture("include/assets/red_wins.png");
    } else if(rightScore > leftScore) {
        winTexture = LoadTexture("include/assets/blue_wins.png");
    } else {
        winTexture = LoadTexture("include/assets/draw.png");
    }

    // load texture to obtain width value
    retryButtonTemp = LoadTexture("include/assets/retry_button.png");

    int retryButtonWidth = retryButtonTemp.width;

    float buttonScale = 0.35f;
    float spacing = 50.0f;

    //Calculate x and y positions
    float screenCenterX = GetScreenWidth() / 2.0f;
    float buttonCenterY = GetScreenHeight() / 2.0f + 150.0f;

    //Draw buttons at the bottom of the black box with spacing between them
    retryButton = std::make_unique<Button>("include/assets/retry_button.png", Vector2{ screenCenterX - (retryButtonWidth * buttonScale) - spacing/2.0f, buttonCenterY}, buttonScale);
    homeButton = std::make_unique<Button>("include/assets/home_button.png", Vector2{ screenCenterX + spacing / 2.0f, buttonCenterY}, buttonScale);

    UnloadTexture(retryButtonTemp);
}

void ResultScene::Update(float deltaTime) {
    //Set mouse cursor to constantly be default
    SetMouseCursor(MOUSE_CURSOR_DEFAULT);

    //Get mouse position
    Vector2 mousePosition = GetMousePosition();

    //Check if left mouse button is pressed
    bool mouse = IsMouseButtonPressed(MOUSE_LEFT_BUTTON);

    //if button is pressed then load the correct screen
    if (retryButton->Hovered(mousePosition) || homeButton->Hovered(mousePosition)) {
        SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
    }
    //Go to a different screen based on the button pressed
    if (retryButton->isPressed(mousePosition, mouse)) {
        LoadScene(new GameScene());
    }

    if (homeButton->isPressed(mousePosition, mouse)) {
        LoadScene(new MenuScene());
    }

    
}

void ResultScene::Draw() {
    // Draw the background
   DrawTexturePro(
        backgroundTexture,
        { 0,0, (float)backgroundTexture.width, (float)backgroundTexture.height }, { 0, 0,(float) GetScreenWidth(), (float)GetScreenHeight() },
        {0,0},0.0f,
        WHITE
   );

   //Get dimensions to create a box in the center of the screen
   float boxX = (GetScreenWidth() - 700.0f) / 2.0f;
   float boxY = (GetScreenHeight() - 500.0f) / 2.0f;

   //Create a semi transparent black box
   DrawRectangleRounded({boxX, boxY, 700, 500}, 0.15f, 16, Fade(BLACK, 0.7f));

   //Win banner scale
   float scale = 600.0f /  winTexture.width;

   //Win texture width and height
   float scaledWidth = winTexture.width * scale;
   float scaledHeight = winTexture.height * scale;

   //Position the texture 
   resultPosition.x = (GetScreenWidth()- scaledWidth)/ 2.0f;
   resultPosition.y = (GetScreenHeight() - scaledHeight) / 2.0f - 150.0f;

   //Draw the win texture
   DrawTextureEx(winTexture, resultPosition, 0.0f, scale, WHITE);

   // Get the value of the score text width using font size 150
   int scoreWidth = MeasureText(TextFormat("%d : %d", leftScore, rightScore), 150);

   // Draw the score text in the black box
   if (leftScore > rightScore) {
        DrawTextEx(SettingsScene::getGameFont(), TextFormat("%d : %d", leftScore, rightScore), (Vector2){(float)(GetScreenWidth()/2 - scoreWidth/2 + 60), (float)(GetScreenHeight()/2-35)}, SettingsScene::getGameFontSize() * 150, 4, RED);
   } else if (rightScore > leftScore) {
        DrawTextEx(SettingsScene::getGameFont(), TextFormat("%d : %d", leftScore, rightScore), (Vector2){(float)(GetScreenWidth()/2 - scoreWidth/2 + 60), (float)(GetScreenHeight()/2-35)}, SettingsScene::getGameFontSize() * 150, 4, BLUE);
   } else {
        DrawTextEx(SettingsScene::getGameFont(), TextFormat("%d : %d", leftScore, rightScore), (Vector2){(float)(GetScreenWidth()/2 - scoreWidth/2 + 60), (float)(GetScreenHeight()/2-35)}, SettingsScene::getGameFontSize() * 150, 4, WHITE);
   }

    // Draw buttons
    retryButton->Draw(GetMousePosition());
    homeButton->Draw(GetMousePosition());
}