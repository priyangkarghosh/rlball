#pragma once
#include "core/scene/Scene.hpp"
#include "raylib/raylib.h"
#include "asset/button.hpp"

class SettingsScene : public Scene {
public:
    SettingsScene();            
    ~SettingsScene();           

    void Load() override;   
    void Update(float deltaTime) override; 
    void Draw() override; 

private:
    Button* returnMainButton;
    Button* emptyBoxButton1;
    Button* emptyBoxButton2;
    Button* checkedBoxButton;

    void createDifficultyBlock();
    void createVolumeBlock();
};