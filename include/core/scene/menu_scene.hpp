#pragma once
#include "core/scene/scene.hpp"
#include "raylib/raylib.h"

class MenuScene : public Scene {
public:
    MenuScene();            
    ~MenuScene();           

    void Load() override;   
    void Update() override; 
    void Draw() override;   

private:
};