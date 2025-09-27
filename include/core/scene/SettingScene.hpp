#pragma once
#include "core/scene/Scene.hpp"
#include "raylib/raylib.h"
#include "asset/button.hpp"

class SettingScene : public Scene {
public:
    SettingScene();            
    ~SettingScene();           

    void Load() override;   
    void Update() override; 
    void Draw() override; 

private:
    Button* returnMainButton;
    Button* emptyBoxButton1;
    Button* emptyBoxButton2;
    Button* checkedBoxButton;

    void createDifficultyBlock();
    void createVolumeBlock();
};