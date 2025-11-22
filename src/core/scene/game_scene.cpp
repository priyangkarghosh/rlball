#include "core/scene/game_scene.hpp"
#include <iostream>

void GameScene::Load() {
    // Create the physics world
    // 4 substeps for stability, 50 pixels = 1 meter
    world = std::make_unique<World>();
    renderStyle = RenderStyle();

    // Get the Box2D world ID
    b2WorldId worldId = world->GetWorldId();
    arenaPosPixels = {640.0f, 360.0f};
    arenaSizePixels = {760.0f, 560.0f};
    goalWidthPixels = 160.0f;
    goalDepthPixels = 100.0f;

    // setup arena
    arenaProps = {
        .position = world->PixelsToMeters(b2Vec2{640.0f, 360.0f}),
        .size = world->PixelsToMeters(b2Vec2{760.0f, 560.0f}),
        .cornerRadius = world->PixelsToMeters(120.0f),
        .bevelSegments = 8,
        .goalWidth = world->PixelsToMeters(160.0f),
        .goalDepth = world->PixelsToMeters(100.0f),
        .wallThickness = 0.2f
    };
    arena = std::make_unique<Arena>(*world, arenaProps);
    
    // setup cars
    carProps = CarProperties{};

    b2Vec2 playerStartPos = world->PixelsToMeters(b2Vec2{400.0f, 300.0f});
    playerCar = std::make_unique<Car>(*world, carProps, playerStartPos, 0);

    b2Vec2 agentCarStartPos = world->PixelsToMeters(b2Vec2{600.0f, 300.0f});
    agentCar = std::make_unique<Car>(*world, carProps, agentCarStartPos, 0);
    
    // create the RL agent to control the agent car
    agent = std::make_unique<Agent>(*agentCar);
    agent->SetActionRepeat(8);
    
    // create the ball
    b2Vec2 ballStartPosition = world->PixelsToMeters(b2Vec2{640.0f, 360.0f});
    ball = std::make_unique<Ball>(*world, ballStartPosition, world->PixelsToMeters(25.0f));

    // Initialize the Python interpreter using PyConfig
    PyStatus status;
    PyConfig config;

    PyConfig_InitPythonConfig(&config);

    // Set the Python home directory
    status = PyConfig_SetString(&config, &config.home, L"python");
    std::cout << config.home << std::endl;
    if (PyStatus_Exception(status)) {
        std::cerr << "Failed to set Python home: " << status.err_msg << std::endl;
        PyConfig_Clear(&config);
        return;
    }

    // Initialize Python with this config
    status = Py_InitializeFromConfig(&config);
    PyConfig_Clear(&config);

    if (PyStatus_Exception(status)) {
        std::cerr << "Failed to initialize Python: " << status.err_msg << std::endl;
        Py_ExitStatusException(status);
        return;
    }

    if (!Py_IsInitialized()) {
        std::cerr << "Failed to initialize Python!" << std::endl;
        return;
    }

    // Run the command directly
    const char* code = "import torch\n"
                    "print(torch.__version__)";
    int result = PyRun_SimpleString(code);
    if (result != 0) {
        std::cerr << "Error running Python code!" << std::endl;
    }

    // Finalize the interpreter
    Py_Finalize();
}

void GameScene::ResetPositions() {
    // Reset Ball
    b2Body_SetTransform(ball->GetBodyId(), world->PixelsToMeters((b2Vec2){640.0f, 360.0f}), b2MakeRot(0));
    b2Body_SetLinearVelocity(ball->GetBodyId(), {0, 0});
    b2Body_SetAngularVelocity(ball->GetBodyId(), 0);
}

void GameScene::Update(float deltaTime) {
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
    if (agent) agent->Update(deltaTime);
}

void GameScene::FixedUpdate(float fixedDeltaTime) {
    // update car physics
    playerCar->Update(fixedDeltaTime);
    agentCar->Update(fixedDeltaTime);
    
    // step the physics world
    world->Tick(fixedDeltaTime);

    b2Vec2 ballPosPixels = world->MetersToPixels(ball->Position());
    b2Vec2 ballPos = world->MetersToPixels(ball->Position());
    float ballRadius = world->MetersToPixels(ball->Radius());

    // Left goal (red)
    if (ballPos.x - ballRadius <= arenaPosPixels.x - arenaSizePixels.x / 2 &&
        ballPos.y >= arenaPosPixels.y - goalWidthPixels / 2 &&
        ballPos.y <= arenaPosPixels.y + goalWidthPixels / 2)
    {
        rightScore++;
        ResetPositions();
    }

    // Right goal (blue)
    if (ballPos.x + ballRadius >= arenaPosPixels.x + arenaSizePixels.x / 2 &&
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

    CalculateReward(*playerCar);
}

float GameScene::CalculateReward(const Car& car) const {
    float reward = 0.0f;
    float targetX = arenaProps.position.x + arenaProps.size.x / 2;
    float ballToGoalDir = 1.0f;
    
    b2Vec2 carPos = car.Position();
    b2Vec2 ballPos = ball->Position();
    b2Vec2 ballVel = ball->Velocity();
    float distToBall = b2Length(b2Sub(ballPos, carPos));
    float maxDist = arenaProps.size.x / 2;
    
    // dense 1 --> ball touch
    if (distToBall < ball->Radius() * 1.5f) {
        float ballSpeed = b2Length(ballVel);
        float velTowardGoal = ballVel.x * ballToGoalDir;
        
        // base touch reward
        reward += 6.0f;
        
        // Reward hitting toward goal
        if (velTowardGoal > 0)
            reward += std::min(velTowardGoal * 0.5f, 3.0f);
        
        // reward hard hits
        reward += std::min(ballSpeed * 0.5f, 6.0f);

        // penalize killing ball momentum
        if (ballSpeed < 0.4f) reward -= 3.0f;
        
        // bonus for hitting with front of car
        b2Vec2 carToBall = b2Normalize(b2Sub(ballPos, carPos));
        b2Vec2 frontDirection = b2Body_GetWorldVector(car.GetBodyId(), {0, 1});
        float frontAlignment = std::max(0.0f, b2Dot(frontDirection, carToBall));
        reward += frontAlignment * 3.0f;
    }
    
    // dense 2 --> positioning
    b2Vec2 carVel = b2Body_GetLinearVelocity(car.GetBodyId());
    b2Vec2 carToBall = b2Sub(ballPos, carPos);
    b2Vec2 carToBallNorm = b2Normalize(carToBall);

    // Always reward moving toward ball, but scale by distance
    float velocityTowardBall = std::max(0.0f, b2Dot(carVel, carToBallNorm));
    float normalizedDist = std::clamp(distToBall / maxDist, 0.0f, 1.0f);

    // Scale the reward by distance - matters more when far away
    reward += velocityTowardBall * normalizedDist * 0.5f;  // 0 to 0.5

    // Small penalty for being far
    reward -= normalizedDist * 0.3f;  // 0 to -0.3

    // Small bonus for being close
    reward += (1.0f - normalizedDist) * 0.3f;  // 0 to 0.3
    std::cout << reward << std::endl;
    return reward;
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
    DrawText("Controls:", 10, 10, 20, WHITE);
    DrawText("W/S or Up/Down - Drive", 10, 35, 18, WHITE);
    DrawText("A/D or Left/Right - Steer", 10, 55, 18, WHITE);
    DrawText("Space - Boost", 10, 75, 18, WHITE);
    
    // Draw boost meter
    float boostPercentage = playerCar->CurrentBoostPercentage();
    DrawText("Boost:", 10, 170, 20, WHITE);
    DrawRectangle(70, 170, boostPercentage * 2, 20, ORANGE);
    DrawRectangleLines(70, 170, 200, 20, WHITE);
    
    // Draw speed
    float speed = playerCar->Speed();
    DrawText(TextFormat("Speed: %.1f m/s", speed), 10, 200, 18, WHITE);

    this->DrawUI();

    if (timer <= 0) {
        // Calculate x position to center text based on text width
        if (leftScore > rightScore) {
            DrawText("Red Wins", 1280/2 - 100, 180, 50, ORANGE);
        } else if (rightScore > leftScore) {
            DrawText("Blue Wins", 1280/2 - 100, 180, 50, ORANGE);
        } else {
            DrawText("It's a Draw!", 1280/2 - 120, 180, 50, ORANGE);
        }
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
    DrawText(timeText, centerX - MeasureText(timeText, timerFontSize) / 2, 20, timerFontSize, RAYWHITE);
}