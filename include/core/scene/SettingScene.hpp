#pragma once
#include "core/scene/Scene.hpp"
#include "raylib/raylib.h"

class SettingScene : public Scene {
public:
    SettingScene();            
    ~SettingScene();           

    void Load() override;   
    void Update() override; 
    void Draw() override;   

private:
};