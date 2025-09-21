#pragma once
#include "core/scene/scene.hpp"
#include "raylib/raylib.h"

class GameScene : public Scene {
public:
    GameScene();            
    ~GameScene();           

    void Load() override;   
    void Update() override; 
    void Draw() override;   

private:
};