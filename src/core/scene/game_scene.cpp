#include "box2d/box2d.h"
#include "raylib.h"
#include "core/scene/scene.hpp"
#include "core/scene/game_scene.hpp"
#include "core/scene/menu_scene.hpp"
#include "core/physics/world.hpp"
#include "core/entity/car.hpp"

GameScene::GameScene() 
    : world(nullptr), 
      ballBody(b2_nullBodyId),
      playerCar(nullptr) {
    agentCar = nullptr;
    agent = nullptr;
}

GameScene::~GameScene() {
    // Clean up agent
    if (agent) {
        delete agent;
        agent = nullptr;
    }
    // Clean up agent car
    if (agentCar) {
        delete agentCar;
        agentCar = nullptr;
    }
    // Clean up car
    if (playerCar) {
        delete playerCar;
        playerCar = nullptr;
    }
    
    // Clean up world (will destroy all Box2D bodies)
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
    
    // Initialize car properties
    carProps = CarProperties::Default();
    
    // Create the player car at position (200, 300) pixels
    b2Vec2 carStartPos = world->PixelsToMeters((b2Vec2){200.0f, 300.0f});
    playerCar = new Car(worldId, &carProps, carStartPos, 0);
    
    // Create the agent car at a different start position (600, 300)
    b2Vec2 agentCarStartPos = world->PixelsToMeters((b2Vec2){600.0f, 300.0f});
    agentCar = new Car(worldId, &carProps, agentCarStartPos, 0);
    
    // Create the RL agent to control the agent car
    agent = new Agent(agentCar);
    agent->SetActionRepeat(8);
    
    // Create a ball that can be pushed around at screen position (400, 300) pixels
    b2Vec2 ballPixelPosition = (b2Vec2){400.0f, 300.0f};
    
    // Create the ball body
    b2BodyDef ballDef = b2DefaultBodyDef();
    ballDef.type = b2_dynamicBody;
    ballDef.position = world->PixelsToMeters(ballPixelPosition);
    ballDef.linearDamping = 0.8f;  // More damping for realistic ball
    ballDef.angularDamping = 0.5f;
    
    ballBody = b2CreateBody(worldId, &ballDef);
    
    // Create the ball shape with a radius of 25 pixels
    float radiusPixels = 25.0f;
    float radiusMeters = world->PixelsToMeters(radiusPixels);
    
    b2Circle circle;
    circle.center = (b2Vec2){0, 0};
    circle.radius = radiusMeters;
    
    b2ShapeDef shapeDef = b2DefaultShapeDef();
    shapeDef.density = 0.5f;  // Lighter than the car
    shapeDef.material.friction = 0.3f;
    shapeDef.material.restitution = 0.7f;  // Bouncy ball
    
    b2CreateCircleShape(ballBody, &shapeDef, &circle);
    
    // Create ground/walls so objects stay in bounds
    CreateBoundaries();
}

void GameScene::CreateBoundaries() {
    b2WorldId worldId = world->GetWorldId();
    
    // Screen dimensions
    float screenWidth = 800.0f;
    float screenHeight = 600.0f;
    float wallThickness = 20.0f;
    
    // Ground (bottom)
    b2BodyDef groundDef = b2DefaultBodyDef();
    groundDef.type = b2_staticBody;
    groundDef.position = world->PixelsToMeters((b2Vec2){screenWidth/2, screenHeight - wallThickness/2});
    b2BodyId ground = b2CreateBody(worldId, &groundDef);
    
    b2Polygon groundBox = b2MakeBox(
        world->PixelsToMeters(screenWidth/2),
        world->PixelsToMeters(wallThickness/2)
    );
    b2ShapeDef groundShapeDef = b2DefaultShapeDef();
    b2CreatePolygonShape(ground, &groundShapeDef, &groundBox);
    
    // Ceiling (top)
    b2BodyDef ceilingDef = b2DefaultBodyDef();
    ceilingDef.type = b2_staticBody;
    ceilingDef.position = world->PixelsToMeters((b2Vec2){screenWidth/2, wallThickness/2});
    b2BodyId ceiling = b2CreateBody(worldId, &ceilingDef);
    
    b2Polygon ceilingBox = b2MakeBox(
        world->PixelsToMeters(screenWidth/2),
        world->PixelsToMeters(wallThickness/2)
    );
    b2CreatePolygonShape(ceiling, &groundShapeDef, &ceilingBox);
    
    // Left wall
    b2BodyDef leftDef = b2DefaultBodyDef();
    leftDef.type = b2_staticBody;
    leftDef.position = world->PixelsToMeters((b2Vec2){wallThickness/2, screenHeight/2});
    b2BodyId leftWall = b2CreateBody(worldId, &leftDef);
    
    b2Polygon leftBox = b2MakeBox(
        world->PixelsToMeters(wallThickness/2),
        world->PixelsToMeters(screenHeight/2)
    );
    b2CreatePolygonShape(leftWall, &groundShapeDef, &leftBox);
    
    // Right wall
    b2BodyDef rightDef = b2DefaultBodyDef();
    rightDef.type = b2_staticBody;
    rightDef.position = world->PixelsToMeters((b2Vec2){screenWidth - wallThickness/2, screenHeight/2});
    b2BodyId rightWall = b2CreateBody(worldId, &rightDef);
    
    b2Polygon rightBox = b2MakeBox(
        world->PixelsToMeters(wallThickness/2),
        world->PixelsToMeters(screenHeight/2)
    );
    b2CreatePolygonShape(rightWall, &groundShapeDef, &rightBox);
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
    
    // Reset positions with R
    if (IsKeyPressed(KEY_R)) {
        // Reset car
        b2Vec2 carResetPos = world->PixelsToMeters((b2Vec2){200.0f, 300.0f});
        //playerCar->Reset(carResetPos, 0);
        
        // Reset ball
        b2Vec2 ballResetPos = world->PixelsToMeters((b2Vec2){400.0f, 300.0f});
        b2Rot rotation = b2Body_GetRotation(ballBody);
        b2Body_SetTransform(ballBody, ballResetPos, rotation);
        b2Body_SetLinearVelocity(ballBody, (b2Vec2){0, 0});
        b2Body_SetAngularVelocity(ballBody, 0);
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
    
    // Draw boundaries
    float screenWidth = 800.0f;
    float screenHeight = 600.0f;
    float wallThickness = 20.0f;
    
    // Draw walls
    DrawRectangle(0, 0, screenWidth, wallThickness, GRAY);  // Top
    DrawRectangle(0, screenHeight - wallThickness, screenWidth, wallThickness, GRAY);  // Bottom
    DrawRectangle(0, 0, wallThickness, screenHeight, GRAY);  // Left
    DrawRectangle(screenWidth - wallThickness, 0, wallThickness, screenHeight, GRAY);  // Right
    
    // Draw the ball
    b2Vec2 ballPosMeters = b2Body_GetPosition(ballBody);
    b2Vec2 ballPosPixels = world->MetersToPixels(ballPosMeters);
    float ballAngle = b2Rot_GetAngle(b2Body_GetRotation(ballBody));
    
    DrawCircle(ballPosPixels.x, ballPosPixels.y, 25, WHITE);
    
    // Draw a line on ball to show rotation
    float ballLineEndX = ballPosPixels.x + cosf(ballAngle) * 20;
    float ballLineEndY = ballPosPixels.y + sinf(ballAngle) * 20;
    DrawLine(ballPosPixels.x, ballPosPixels.y, ballLineEndX, ballLineEndY, BLACK);
    
    // Draw the car using the new shape system
    DrawCar();
    // Draw agent car
    DrawAgentCar();
    
    // Draw UI
    DrawText("Controls:", 10, 10, 20, WHITE);
    DrawText("W/S or Up/Down - Drive", 10, 35, 18, WHITE);
    DrawText("A/D or Left/Right - Steer", 10, 55, 18, WHITE);
    DrawText("Space - Boost", 10, 75, 18, WHITE);
    DrawText("Left Shift - Handbrake/Drift", 10, 95, 18, WHITE);
    DrawText("R - Reset", 10, 115, 18, WHITE);
    
    // Draw boost meter
    float boostPercentage = playerCar->CurrentBoostPercentage();
    DrawText("Boost:", 10, 150, 20, WHITE);
    DrawRectangle(70, 150, boostPercentage * 2, 20, ORANGE);
    DrawRectangleLines(70, 150, 200, 20, WHITE);
    
    // Draw speed
    float speed = playerCar->Speed();
    DrawText(TextFormat("Speed: %.1f m/s", speed), 10, 180, 18, WHITE);
}

void GameScene::DrawCar() {
    b2Vec2 carPosMeters = playerCar->Position();
    b2Vec2 carPosPixels = world->MetersToPixels(carPosMeters);
    float carAngle = playerCar->Angle();
    
    // Car color changes when boosting
    Color carColor = playerCar->IsBoosting() ? SKYBLUE : BLUE;
    
    // Draw car body using vertices from CarShape
    const auto& vertices = carProps.shape.vertices;
    if (vertices.size() >= 3) {
        // Convert car shape vertices to screen coordinates
        Vector2* screenVertices = new Vector2[vertices.size()];
        
        for (size_t i = 0; i < vertices.size(); ++i) {
            // Rotate vertex by car angle
            float rotatedX = vertices[i].x * cosf(carAngle) - vertices[i].y * sinf(carAngle);
            float rotatedY = vertices[i].x * sinf(carAngle) + vertices[i].y * cosf(carAngle);
            
            // Convert to pixels and offset by car position
            screenVertices[i].x = carPosPixels.x + world->MetersToPixels(rotatedX);
            screenVertices[i].y = carPosPixels.y + world->MetersToPixels(rotatedY);
        }
        
        // Draw the car shape as a polygon
        // Note: Raylib doesn't have a direct polygon fill function, so we'll draw it as lines
        for (size_t i = 0; i < vertices.size(); ++i) {
            size_t nextIndex = (i + 1) % vertices.size();
            DrawLineV(screenVertices[i], screenVertices[nextIndex], carColor);
        }
        delete[] screenVertices;
    }
    
    // Draw tires
    const auto& tires = playerCar->GetTires();
    const auto& tirePositions = carProps.shape.tirePositions;
    
    for (size_t i = 0; i < tires.size() && i < tirePositions.size(); ++i) {
        // Get tire position in world space
        float rotatedX = tirePositions[i].x * cosf(carAngle) - tirePositions[i].y * sinf(carAngle);
        float rotatedY = tirePositions[i].x * sinf(carAngle) + tirePositions[i].y * cosf(carAngle);
        
        Vector2 tireScreenPos = {
            carPosPixels.x + world->MetersToPixels(rotatedX),
            carPosPixels.y + world->MetersToPixels(rotatedY)
        };
        
        // Draw tire as a small rectangle
        float tireWidthPixels = world->MetersToPixels(carProps.tireWidth);
        float tireHeightPixels = world->MetersToPixels(carProps.tireHeight);
        
        Rectangle tireRect = {
            tireScreenPos.x, 
            tireScreenPos.y, 
            tireWidthPixels, 
            tireHeightPixels
        };
        Vector2 tireOrigin = {tireWidthPixels/2, tireHeightPixels/2};
        
        DrawRectanglePro(tireRect, tireOrigin, carAngle * RAD2DEG, DARKBROWN);
    }
}

void GameScene::DrawAgentCar() {
    if (!agentCar) return;
    b2Vec2 carPosMeters = agentCar->Position();
    b2Vec2 carPosPixels = world->MetersToPixels(carPosMeters);
    float carAngle = agentCar->Angle();
    
    // Distinct color for agent car
    Color carColor = RED;
    
    const auto& vertices = carProps.shape.vertices;
    if (vertices.size() >= 3) {
        Vector2* screenVertices = new Vector2[vertices.size()];
        for (size_t i = 0; i < vertices.size(); ++i) {
            float rotatedX = vertices[i].x * cosf(carAngle) - vertices[i].y * sinf(carAngle);
            float rotatedY = vertices[i].x * sinf(carAngle) + vertices[i].y * cosf(carAngle);
            screenVertices[i].x = carPosPixels.x + world->MetersToPixels(rotatedX);
            screenVertices[i].y = carPosPixels.y + world->MetersToPixels(rotatedY);
        }
        for (size_t i = 0; i < vertices.size(); ++i) {
            size_t nextIndex = (i + 1) % vertices.size();
            DrawLineV(screenVertices[i], screenVertices[nextIndex], carColor);
        }
        delete[] screenVertices;
    }
    
    const auto& tires = agentCar->GetTires();
    const auto& tirePositions = carProps.shape.tirePositions;
    for (size_t i = 0; i < tires.size() && i < tirePositions.size(); ++i) {
        float rotatedX = tirePositions[i].x * cosf(carAngle) - tirePositions[i].y * sinf(carAngle);
        float rotatedY = tirePositions[i].x * sinf(carAngle) + tirePositions[i].y * cosf(carAngle);
        Vector2 tireScreenPos = {
            carPosPixels.x + world->MetersToPixels(rotatedX),
            carPosPixels.y + world->MetersToPixels(rotatedY)
        };
        float tireWidthPixels = world->MetersToPixels(carProps.tireWidth);
        float tireHeightPixels = world->MetersToPixels(carProps.tireHeight);
        Rectangle tireRect = {tireScreenPos.x, tireScreenPos.y, tireWidthPixels, tireHeightPixels};
        Vector2 tireOrigin = {tireWidthPixels/2, tireHeightPixels/2};
        DrawRectanglePro(tireRect, tireOrigin, carAngle * RAD2DEG, MAROON);
    }
}