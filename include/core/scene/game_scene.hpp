#pragma once
#include "box2d/box2d.h"
#include "core/scene/scene.hpp"
#include "core/physics/world.hpp"
#include "core/physics/arena.hpp"
#include "core/entity/car.hpp"
#include "core/agent/agent.hpp"

class GameScene : public Scene {
private:
    // physics world
    World* world;
    Arena* arena;
   
    // game objects
    b2BodyId ballBody;
    Car* playerCar;
    Car* agentCar;
    CarProperties carProps;
    Agent* agent;
    
    // helper methods
    void DrawCar();
    void DrawAgentCar();

public:
    GameScene();
    ~GameScene();
   
    void Load();
    void Update(float deltaTime);
    void FixedUpdate(float fixedDeltaTime);
    void Draw();
};