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

    bool* getDiffStateArray();

private:
    Button* returnMainButton;
    Button* emptyBoxButtonArray[3];
    Button* checkedBoxButton;

    void createDifficultyBlock();
    void createVolumeBlock();
};