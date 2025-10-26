#pragma once
#include "core/scene/Scene.hpp"
#include "raylib/raylib.h"
#include "asset/button.hpp"
#include "asset/slidebar.hpp"

class SettingsScene : public Scene {
public:
    SettingsScene();            
    ~SettingsScene();           

    void Load() override; 
    void Update(float deltaTime) override;
    void Draw() override;

    static bool* getDiffStateArray();

private:
    Texture2D backgroundTexture;
    Texture2D boardTexture;

    Button* returnMainButton;
    Button* emptyBoxButtonArray[3];
    Button* checkedBoxButton;

    static bool diffStateArray[3];

    SlideBar* volumeBar;

    void createDifficultyBlock();
    void createVolumeBlock();
};