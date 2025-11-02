#include "box2d/box2d.h"
#include "raylib.h"
#include "core/scene/scene.hpp"
#include "core/scene/game_scene.hpp"
#include "core/scene/menu_scene.hpp"
#include "core/physics/world.hpp"
#include "core/physics/arena.hpp"
#include "core/entity/car.hpp"

GameScene::GameScene() : 
    world(nullptr), 
    ball(nullptr),
    playerCar(nullptr),
    agentCar(nullptr),
    agent(nullptr)
{ }

GameScene::~GameScene() {
    // clean up arena
    if (arena) {
        delete arena;
        arena = nullptr;
    }

    // clean up ball
    if (ball) {
        delete ball;
        ball = nullptr;
    }
    
    // clean up car
    if (playerCar) {
        delete playerCar;
        playerCar = nullptr;
    }

    // clean up agent
    if (agentCar) {
        delete agentCar;
        agentCar = nullptr;
    }

    // clean up world
    if (world) {
        delete world;
        world = nullptr;
    }
}

void GameScene::Load() {
    // Create the physics world
    // 4 substeps for stability, 50 pixels = 1 meter
    this->world = new World();
    
    // Get the Box2D world ID
    b2WorldId worldId = world->GetWorldId();
    arenaPosPixels = {640.0f, 360.0f};
    arenaSizePixels = {760.0f, 560.0f};
    goalWidthPixels = 160.0f;
    goalDepthPixels = 100.0f;


    arena = new Arena(
        this->world, 
        world->PixelsToMeters(arenaPosPixels), 
        world->PixelsToMeters(arenaSizePixels), 
        world->PixelsToMeters(120.0f), 8, 
        world->PixelsToMeters(goalWidthPixels), 
        world->PixelsToMeters(goalDepthPixels)
    );
    
    // Initialize car properties
    carProps = CarProperties::Default();
    
    // Create the player car at position (400, 300) pixels
    b2Vec2 carStartPos = world->PixelsToMeters((b2Vec2){400.0f, 300.0f});
    playerCar = new Car(world, &carProps, carStartPos, 0);
    
    // Create the agent car at a different start position (600, 300)
    b2Vec2 agentCarStartPos = world->PixelsToMeters((b2Vec2){600.0f, 300.0f});
    agentCar = new Car(world, &carProps, agentCarStartPos, 0);
    
    // Create the RL agent to control the agent car
    agent = new Agent(agentCar);
    agent->SetActionRepeat(8);
    
    // create theball
    b2Vec2 ballStartPosition = world->PixelsToMeters((b2Vec2){640.0f, 360.0f});
    ball = new Ball(world, ballStartPosition, world->PixelsToMeters(20.0f));
}

void GameScene::ResetPositions() {
    // Reset Ball
    b2Body_SetTransform(ball->GetBodyId(), world->PixelsToMeters((b2Vec2){640.0f, 360.0f}), b2MakeRot(0));
    b2Body_SetLinearVelocity(ball->GetBodyId(), {0, 0});
    b2Body_SetAngularVelocity(ball->GetBodyId(), 0);

    // Reset Player Car
    b2Body_SetTransform(playerCar->GetBodyId(), world->PixelsToMeters((b2Vec2){400.0f, 300.0f}), b2MakeRot(0));
    b2Body_SetLinearVelocity(playerCar->GetBodyId(), {0, 0});
    b2Body_SetAngularVelocity(playerCar->GetBodyId(), 0);

    // Reset Agent Car
    b2Body_SetTransform(agentCar->GetBodyId(), world->PixelsToMeters((b2Vec2){600.0f, 300.0f}), b2MakeRot(3.14159f));
    b2Body_SetLinearVelocity(agentCar->GetBodyId(), {0, 0});
    b2Body_SetAngularVelocity(agentCar->GetBodyId(), 0);
}



void GameScene::Update(float deltaTime) {
    // Handle input for the player car
    float driveInput = 0;
    float steerInput = 0;
    
    // Drive controls (W/S or Up/Down)
    if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP)) {
        driveInput = 1.0f;
    }
    if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN)) {
        driveInput = -1.0f;
    }
    
    // Steering controls (A/D or Left/Right)
    if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) {
        steerInput = -1.0f;
    }
    if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) {
        steerInput = 1.0f;
    }
    
    // Set car inputs
    playerCar->SetDriving(driveInput);
    playerCar->SetSteering(steerInput);
    playerCar->SetBoost(IsKeyDown(KEY_SPACE));
    //playerCar->SetDrift(IsKeyDown(KEY_LEFT_SHIFT));
    
    // Update agent for its car
    if (agent) {
        agent->Update(deltaTime);
    }
}

void GameScene::FixedUpdate(float fixedDeltaTime) {
    // Update car physics
    playerCar->Update(fixedDeltaTime);
    if (agentCar) {
        agentCar->Update(fixedDeltaTime);
    }
    
    // Step the physics world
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
    if (timer <= -10) {
        
        Scene::LoadScene(new MenuScene());
    }   
}

void GameScene::Draw() {
    ClearBackground(DARKGRAY);
    
    //draw scores
    DrawText(TextFormat("Red: %d", leftScore), 1280/2-100  , 50, 30, RED);
    DrawText(TextFormat("Blue: %d", rightScore), 1280/2, 50, 30, BLUE);
    
   // Time display (clamped)
    int displayTime = timer > 0 ? timer : 0;
    DrawText(TextFormat("Time left: %d", displayTime), 1280/2 - 100, 20, 30, GREEN);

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

    // Draw left goal (red)
DrawRectangle(
    arenaPosPixels.x - arenaSizePixels.x / 2 - goalDepthPixels,  
    arenaPosPixels.y - goalWidthPixels / 2,                   
    goalDepthPixels,                                            
    goalWidthPixels,                                            
    RED
);

// Draw right goal (blue)
DrawRectangle(
    arenaPosPixels.x + arenaSizePixels.x / 2,               
    arenaPosPixels.y - goalWidthPixels / 2,                  
    goalDepthPixels,                                      
    goalWidthPixels,                                
    BLUE
);

    // draw the arena
    this->arena->Draw(GRAY, GREEN, true);
    
    // draw the diff cars
    this->playerCar->Draw(RED, BLACK);
    this->agentCar->Draw(GREEN, BLACK);
    this->ball->Draw(WHITE, BLACK);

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

GameScene::Observation GameScene::GetObservation() const {
    b2Vec2 agentPos = agentCar->Position();
    b2Vec2 ballPos = ball->Position();
    Observation obs;
    obs.agent_x = agentPos.x;
    obs.agent_y = agentPos.y;
    obs.ball_x = ballPos.x;
    obs.ball_y = ballPos.y;
    return obs;
}

float GameScene::ComputeReward() const {
    // simple shaping: encourage getting close to ball
    b2Vec2 agentPos = agentCar->Position();
    b2Vec2 ballPos = ball->Position();
    float dist = b2Distance(agentPos, ballPos);
    return -dist;
}
