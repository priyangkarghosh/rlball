#pragma once
#include "core/scene/Scene.hpp"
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