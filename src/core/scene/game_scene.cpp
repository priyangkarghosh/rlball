#include "core/scene/game_scene.hpp"
#include <iostream>

void GameScene::Load(bool headless) {
    std::cout << "[DEBUG] Entered GameScene::Load" << std::endl;
    headlessMode = headless;
    world = std::make_unique<World>();
    renderStyle = RenderStyle();
    std::cout << "[DEBUG] Render style ok" << std::endl;

    b2WorldId worldId = world->GetWorldId();
    arenaPosPixels = {640.0f, 360.0f};
    arenaSizePixels = {760.0f, 560.0f};
    goalWidthPixels = 160.0f;
    goalDepthPixels = 100.0f;

    arenaProps = {
        .position = world->PixelsToMeters(b2Vec2{640.0f, 360.0f}),
        .size = world->PixelsToMeters(b2Vec2{760.0f, 560.0f}),
        .cornerRadius = world->PixelsToMeters(120.0f),
        .bevelSegments = 8,
        .goalWidth = world->PixelsToMeters(b2Vec2{160.0f, 0.0f}).x,
        .goalDepth = world->PixelsToMeters(b2Vec2{100.0f, 0.0f}).x,
        .wallThickness = 0.2f
    };
    arena = std::make_unique<Arena>(*world, arenaProps);

    carProps = CarProperties{};

    b2Vec2 leftStart  = world->PixelsToMeters(b2Vec2{400.0f, 300.0f});
    b2Vec2 rightStart = world->PixelsToMeters(b2Vec2{800.0f, 300.0f});
    playerCar = std::make_unique<Car>(*world, carProps, leftStart, 0);
    agentCar  = std::make_unique<Car>(*world, carProps, rightStart, 0);

    // Ball
    b2Vec2 ballStart = world->PixelsToMeters(b2Vec2{640.0f, 360.0f});
    ball = std::make_unique<Ball>(*world, ballStart, world->PixelsToMeters(20.0f));

    // === Create agents ===
    agentA = std::make_unique<Agent>(*agentCar);
    agentA->SetActionRepeat(8);
    agentA->SetParentScene(this);   //  add this
    agentA->agentID = 1;            // 1 = right side AI

    if (headlessMode) {
        agentB = std::make_unique<Agent>(*playerCar);
        agentB->SetActionRepeat(8);
        agentB->SetParentScene(this);  //  add this too
        agentB->agentID = 0;
    } else {
        bool connected = agentA->ConnectToInferenceServer("127.0.0.1", 6000);
        if (!connected)
            std::cerr << "[WARN] Could not connect to PPO inference server. Falling back to random policy.\n";
    }

    Texture2D pauseButtonTemp = LoadTexture("include/assets/pause_button.png");
    float gameButtonWidth = pauseButtonTemp.width * .15f;
    float gameButtonHeight = pauseButtonTemp.height * .15f;

    Vector2 pauseButtonPosition= { GetScreenWidth() - gameButtonWidth - 20.0f, GetScreenHeight() - gameButtonHeight - 20.0f};

    pauseButton = std::make_unique<Button>("include/assets/pause_button.png", pauseButtonPosition, 0.15f);

    Vector2 backButtonPosition= {20.0f, GetScreenHeight() - gameButtonHeight - 20.0f};
    backButton = std::make_unique<Button>("include/assets/back_button_gamescene.png", backButtonPosition, 0.19f);
    UnloadTexture(pauseButtonTemp);


    std::cout << "[DEBUG] GameScene::Load() completed" << std::endl;
}

void GameScene::Unload() {
    std::cout << "[DEBUG] GameScene::Unload() started" << std::endl;
    
    // Clean up game objects
    // Using smart pointers (unique_ptr), so just reset them
    if (agentA) {
        agentA.reset();
    }
    if (agentB) {
        agentB.reset();
    }
    if (ball) {
        ball.reset();
    }
    if (playerCar) {
        playerCar.reset();
    }
    if (agentCar) {
        agentCar.reset();
    }
    if (arena) {
        arena.reset();
    }
    if (world) {
        world.reset();
    } if (pauseButton) {
        pauseButton.reset();
    }
    
    std::cout << "[DEBUG] GameScene::Unload() completed" << std::endl;
}

void GameScene::ResetPositions() {
    if (!world || !ball || !playerCar || !agentCar) {
        std::cerr << "[WARN] ResetPositions() called before world or entities were initialized!\n";
        return;
    }

    // --- Reset Ball ---
    b2Body_SetTransform(ball->GetBodyId(),
                        world->PixelsToMeters(b2Vec2{640.0f, 360.0f}),
                        b2MakeRot(0));
    b2Body_SetLinearVelocity(ball->GetBodyId(), {0, 0});
    b2Body_SetAngularVelocity(ball->GetBodyId(), 0);

}

void GameScene::Update(float deltaTime) {

    //Set mouse cursor to constantly be default
    SetMouseCursor(MOUSE_CURSOR_DEFAULT);

    //get mouse postion and click
    Vector2 mousePosition = GetMousePosition();
    bool mouseClick = IsMouseButtonPressed(MOUSE_LEFT_BUTTON);
    
     if (backButton->Hovered(mousePosition) || pauseButton->Hovered(mousePosition)) {
        SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
    }

    //Toggle pause
    if ((IsKeyPressed(KEY_P) && pause) || (pauseButton->isPressed(mousePosition, mouseClick) && !pause)) {
        pause = !pause;
    }
    //Pause functionality
    if (pause)
        return;
    //Back button functionality
    if (backButton->isPressed(mousePosition, mouseClick)) {
         LoadScene(new MenuScene());
    }

    // Handle input for the player car
    float driveInput = 0;
    float steerInput = 0;
    
    // drive controls
    if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP)) driveInput = 1.0f;
    if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) driveInput = -1.0f;
    
    // steering controls
    if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) steerInput = -1.0f;
    if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) steerInput = 1.0f;
    
    
    // Set car inputs
    playerCar->SetDriving(driveInput);
    playerCar->SetSteering(steerInput);
    playerCar->SetBoost(IsKeyDown(KEY_SPACE));
    
    // Update agent for its car
    if (agentA) agentA->Update(deltaTime);
}

void GameScene::FixedUpdate(float fixedDeltaTime) {
    //pause functionality
    if (pause) 
        return;

    // update car physics
    playerCar->Update(fixedDeltaTime);
    agentCar->Update(fixedDeltaTime);
    
    // step the physics world
    world->Tick(fixedDeltaTime);

    b2Vec2 ballPosPixels = world->MetersToPixels(ball->Position());
    b2Vec2 ballPos = world->MetersToPixels(ball->Position());

    // Left goal (red)
    if (ballPos.x >= arenaPosPixels.x - arenaSizePixels.x / 2 &&
        ballPos.x <= arenaPosPixels.x - arenaSizePixels.x / 2 + (goalDepthPixels/4) &&
        ballPos.y >= arenaPosPixels.y - goalWidthPixels / 2 &&
        ballPos.y <= arenaPosPixels.y + goalWidthPixels / 2)
    {
        rightScore++;
        ResetPositions();
    }

    // Right goal (blue)
    if (ballPos.x >= arenaPosPixels.x + arenaSizePixels.x / 2 &&
        ballPos.x <= arenaPosPixels.x + arenaSizePixels.x / 2 + goalDepthPixels &&
        ballPos.y >= arenaPosPixels.y - goalWidthPixels / 2 &&
        ballPos.y <= arenaPosPixels.y + goalWidthPixels / 2)
    {
        leftScore++;
        ResetPositions();
    }

    //Timer Updater
    timeAccumulator += fixedDeltaTime;
    if (timeAccumulator >= 1.0f) {
        timer--;  // Decrement timer
        timeAccumulator = 0;  // Reset accumulator
    }

}

void GameScene::Draw() {
    ClearBackground(DARKGRAY);
    
    // draw the arena
    arena->Draw(renderStyle, leftScore, rightScore);
    
    // draw the diff cars
    playerCar->Draw(renderStyle, 0);
    agentCar->Draw(renderStyle, 1);
    ball->Draw(renderStyle);
    
    // Draw UI
    DrawTextEx(SettingsScene::getGameFont(), "Controls:", (Vector2){10.0f, 10.0f}, SettingsScene::getGameFontSize() * 20, 4, WHITE);
    DrawTextEx(SettingsScene::getGameFont(), "W/S or Up/Down - Drive", (Vector2){10.0f, 35.0f}, SettingsScene::getGameFontSize() * 20, 4, WHITE);
    DrawTextEx(SettingsScene::getGameFont(), "A/D or Left/Right - Steer", (Vector2){10.0f, 55.0f}, SettingsScene::getGameFontSize() * 20, 4, WHITE);
    DrawTextEx(SettingsScene::getGameFont(), "Space - Boost", (Vector2){10.0f, 75.0f}, SettingsScene::getGameFontSize() * 20, 4, WHITE);
    
    // Draw boost meter
    float boostPercentage = playerCar->CurrentBoostPercentage();
    DrawTextEx(SettingsScene::getGameFont(), "Boost:", (Vector2){10.0f, 170.0f}, SettingsScene::getGameFontSize() * 20, 4, WHITE);
    DrawRectangle(70, 170, boostPercentage * 2, 20, ORANGE);
    DrawRectangleLines(70, 170, 200, 20, WHITE);
    
    // Draw speed
    float speed = playerCar->Speed();
    DrawTextEx(SettingsScene::getGameFont(), TextFormat("Speed: %.1f m/s", speed), (Vector2){10.0f, 200.0f}, SettingsScene::getGameFontSize() * 20, 4, WHITE);

    this->DrawUI();

    //Switch to result screen when game ends
    if (timer <= -1) {
            Scene::LoadScene(new ResultScene(leftScore, rightScore));
        }
    //Draw back and pause buttons
    if (!pause) {
         pauseButton->Draw(GetMousePosition()); 
         backButton->Draw(GetMousePosition()); } 
    else { 
        pauseButton->Draw(); 
        backButton->Draw(); } 

    //Pause overlay
    if (pause) {
        DrawRectangle(0,0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.5f));
        DrawTextEx(SettingsScene::getGameFont(), "Press p to resume", (Vector2){(float)(GetScreenWidth()/2 - 110), (float)(GetScreenHeight()/2 - 15)}, SettingsScene::getGameFontSize() * 30, 4, WHITE);
    }

 
    

}

void GameScene::DrawUI() {
    static const int screenWidth = GetScreenWidth();
    static const int screenHeight = GetScreenHeight();
    static const int centerX = screenWidth / 2;

    // timer
    char timeText[16];
    int displayTime = timer > 0 ? timer : 0;
    sprintf(timeText, "%02d:%02d", displayTime / 60, displayTime % 60);

    // font sizes
    static const int timerFontSize = 30;

    // draw background strip
    DrawRectangle(0, 0, screenWidth, 60, Fade(BLACK, 0.4f));

    // draw timer in the center
    DrawTextEx(SettingsScene::getGameFont(), timeText, (Vector2){(float)(centerX - MeasureText(timeText, timerFontSize) / 2) + 5, 20.0f}, SettingsScene::getGameFontSize() * timerFontSize, 4, RAYWHITE);

    if (!pause) {
        pauseButton->Draw(GetMousePosition());
    } else {
        pauseButton->Draw();
    }
}

void GameScene::ResetEpisode() {
    std::cout << "[DEBUG] GameScene::ResetEpisode() called" << std::endl;

    // Reset timer
    timer = 2 * 60;

    ResetPositions();

    leftScore = 0;
    rightScore = 0;
}

GameScene::Observation GameScene::GetObservation(int agent_id) const {
    // agent_id == 0 → left car's perspective
    // agent_id == 1 → right car's perspective

    const Car* self;
    const Car* opponent;

    if (agent_id == 0) {
        self     = playerCar.get();
        opponent = agentCar.get();
    } else {
        self     = agentCar.get();
        opponent = playerCar.get();
    }

    b2Vec2 selfPos  = self->Position();
    b2Vec2 otherPos = opponent->Position();
    b2Vec2 ballPos  = ball->Position();

    Observation obs;
    obs.agent_x  = selfPos.x;
    obs.agent_y  = selfPos.y;
    obs.player_x = otherPos.x;
    obs.player_y = otherPos.y;
    obs.ball_x   = ballPos.x;
    obs.ball_y   = ballPos.y;
    return obs;
}

float GameScene::ComputeReward(int agent_id) const {
    const Car* self = (agent_id == 0) ? playerCar.get() : agentCar.get();
    b2Vec2 selfPos = self->Position();
    b2Vec2 ballPos = ball->Position();
    return -b2Distance(selfPos, ballPos);
}