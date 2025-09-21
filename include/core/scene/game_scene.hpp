#pragma once
#include "core/scene/scene.hpp"
#include "box2d/box2d.h"

class GameScene : public Scene {
public:
    GameScene();
    ~GameScene();
    
    void Load() override;
    void Update(float deltaTime) override;
    void FixedUpdate(float fixedDeltaTime) override; 
    void Draw() override;
};