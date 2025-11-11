#include "core/scene/result_scene.hpp"
#include "core/scene/menu_scene.hpp"
#include "core/scene/game_scene.hpp"

ResultScene::ResultScene(int leftScore, int rightScore)
    : leftScore(leftScore), rightScore(rightScore) {}
ResultScene::~ResultScene() {
    UnloadTexture(backgroundTexture);
    UnloadTexture(winTexture);
    if(retryButton) {
        delete retryButton;
        retryButton = nullptr;
    }
    if (homeButton) {
        delete homeButton;
        homeButton = nullptr;
    }
}

void ResultScene::Load() {
    backgroundTexture = LoadTexture("include/assets/soccer_pitch.png");
    if (leftScore > rightScore) {
        winTexture = LoadTexture("include/assets/red_wins.png");
    } else if(rightScore > leftScore) {
        winTexture = LoadTexture("include/assets/blue_wins.png");
    } else {
        winTexture = LoadTexture("include/assets/draw.png");
    }
    Texture2D retryButtonTemp = LoadTexture("include/assets/retry_button.png");


    int retryButtonWidth = retryButtonTemp.width;

    float buttonScale = 0.35f;
    float spacing = 50.0f;


    float boxCenterX = GetScreenWidth() / 2.0f;
    float buttonCenterY = GetScreenHeight() / 2.0f + 150.0f;

    retryButton = new Button("include/assets/retry_button.png", { boxCenterX - (retryButtonWidth * buttonScale) - spacing/2.0f, buttonCenterY}, buttonScale);
    homeButton = new Button("include/assets/home_button.png", { boxCenterX + spacing / 2.0f, buttonCenterY}, buttonScale);

    UnloadTexture(retryButtonTemp);
}
void ResultScene::Update(float deltaTime) {
    SetMouseCursor(MOUSE_CURSOR_DEFAULT);
    if (IsKeyPressed(KEY_ENTER)) {
        LoadScene(new MenuScene());
    }


    
    Vector2 mousePoint = GetMousePosition();


    //Check if left mouse button is pressed
    bool mouse = IsMouseButtonPressed(MOUSE_LEFT_BUTTON);

    
    SetMouseCursor(MOUSE_CURSOR_DEFAULT);
    //if button is pressed then load the correct screen
    if (retryButton->Hovered(mousePoint) || homeButton->Hovered(mousePoint)) {
        SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
    }

    if (retryButton->isPressed(mousePoint, mouse)) {
        LoadScene(new GameScene());
    }

    if (homeButton->isPressed(mousePoint, mouse)) {
        LoadScene(new MenuScene());
    }

    
}

void ResultScene::Draw() {
   DrawTexturePro(
        backgroundTexture,
        { 0,0, (float)backgroundTexture.width, (float)backgroundTexture.height }, { 0, 0,(float) GetScreenWidth(), (float)GetScreenHeight() },
        {0,0},0.0f,
        WHITE
   );

   float boxX = (GetScreenWidth() - 700.0f) / 2.0f;
   float boxY = (GetScreenHeight() - 500.0f) / 2.0f;
   DrawRectangleRounded({boxX, boxY, 700, 500}, 0.15f, 16, Fade(BLACK, 0.7f));

   float targetWidth =  600.0f;

   float scale = targetWidth /  winTexture.width;

   float scaledWidth = winTexture.width * scale;
   float scaledHeight = winTexture.height * scale;


   resultPosition.x = (GetScreenWidth()- scaledWidth)/ 2.0f;
   resultPosition.y = (GetScreenHeight() - scaledHeight) / 2.0f - 150.0f;
   
   int scoreWidth = MeasureText(TextFormat("%d : %d", leftScore, rightScore), 150);
   DrawTextureEx(winTexture, resultPosition, 0.0f, scale, WHITE);

   if (leftScore > rightScore) {
       DrawText(TextFormat("%d : %d", leftScore, rightScore), GetScreenWidth()/2 - scoreWidth/2, GetScreenHeight()/2-35, 150, RED);
   } else if (rightScore > leftScore) {
       DrawText(TextFormat("%d : %d", leftScore, rightScore), GetScreenWidth()/2 - scoreWidth/2, GetScreenHeight()/2-35, 150, BLUE);
   } else {
       DrawText(TextFormat("%d : %d", leftScore, rightScore), GetScreenWidth()/2 - scoreWidth/2, GetScreenHeight()/2-35, 150, WHITE);
   }

    // Draw buttons
    retryButton->Draw(GetMousePosition());
    homeButton->Draw(GetMousePosition());

    
}