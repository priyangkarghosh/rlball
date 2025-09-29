#pragma once
#include "box2d/box2d.h"
#include "core/scene/scene.hpp"
#include "core/physics/world.hpp"
#include "core/entity/car.hpp"

class GameScene : public Scene {
private:
    // physics world
    World* world;
    
    // game objects
    b2BodyId ballBody;
    Car* playerCar;
    CarProperties carProps;
    
    // helper methods
    void CreateBoundaries();
    void DrawCar();

public:
    GameScene();
    ~GameScene();
    
    void Load();
    void Update(float deltaTime);
    void FixedUpdate(float fixedDeltaTime);
    void Draw();
};