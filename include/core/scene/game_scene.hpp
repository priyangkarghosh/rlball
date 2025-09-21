#pragma once
#include "core/scene/scene.hpp"
#include "box2d/box2d.h"

class GameScene : public Scene {
private:
    // box2d setup
    b2WorldId worldId;
    b2BodyId bodyId;
    b2BodyId groundId;
    
    // sim parameters
    float timestep;
    int substepCount;

public:
    GameScene();
    ~GameScene();
    
    void Load() override;
    void Update(float deltaTime) override;
    void Draw() override;
};