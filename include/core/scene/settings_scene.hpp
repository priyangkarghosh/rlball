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
    Texture2D backgroundTexture;

    Button* returnMainButton;
    Button* emptyBoxButtonArray[3];
    Button* checkedBoxButton;

    Button* sliderButton;
    float sliderTotalLen;
    float sliderCurrLen;

    void createDifficultyBlock();
    void createVolumeBlock();
};