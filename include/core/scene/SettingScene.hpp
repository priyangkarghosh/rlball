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

    bool* getDiffStateArray();

private:
    Button* returnMainButton;
    Button* emptyBoxButtonArray[3];
    Button* checkedBoxButton;

    void createDifficultyBlock();
    void createVolumeBlock();
};