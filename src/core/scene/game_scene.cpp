#include "core/scene/game_scene.hpp"

void GameScene::Load() {
    // Create the physics world
    // 4 substeps for stability, 50 pixels = 1 meter
    world = std::make_unique<World>();
    renderStyle = RenderStyle();

    // Get the Box2D world ID
    b2WorldId worldId = world->GetWorldId();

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
    ball = std::make_unique<Ball>(*world, ballStartPosition, world->PixelsToMeters(20.0f));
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
}

void GameScene::Draw() {
    ClearBackground(DARKGRAY);
    
    // draw the arena
    arena->Draw(renderStyle);
    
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
}