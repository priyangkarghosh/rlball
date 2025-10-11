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

    arena = new Arena(
        this->world, 
        world->PixelsToMeters((b2Vec2){640.0f, 360.0f}), 
        world->PixelsToMeters((b2Vec2){760.0f, 560.0f}), 
        world->PixelsToMeters(120.0f), 8, 
        world->PixelsToMeters(160.0f), 
        world->PixelsToMeters(100.0f)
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
}

void GameScene::Draw() {
    ClearBackground(DARKGRAY);
    
    // Draw the arena with optional debug visualization
    // Pass 50.0f as the meters-to-pixels conversion factor
    this->arena->Draw(true);
    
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