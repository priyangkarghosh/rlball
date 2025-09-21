#pragma once
#include "core/scene/scene.hpp"
#include "raylib/raylib.h"

class MenuScene : public Scene {
private:

public:
    MenuScene();            
    ~MenuScene();           

    void Load() override;   
    void Update(float deltaTime) override; 
    void Draw() override;   
};