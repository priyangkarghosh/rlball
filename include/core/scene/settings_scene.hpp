#pragma once
#include "raylib/raylib.h"
#include "core/scene/scene.hpp"
#include "core/scene/menu_scene.hpp"
#include "core/ui/button.hpp"
#include "core/ui/slidebar.hpp"

class SettingsScene : public Scene {
public:
    SettingsScene();            
    ~SettingsScene();           

    void Load() override; 
    void Unload() override;
    void Update(float deltaTime) override;
    void Draw() override;

    static bool* getDiffStateArray();

    static float getVolumeRatio();

    static Font getGameFont();
    static float getGameFontSize();

    const char* Name() const { return "SettingsScene"; }

private:
    Texture2D backgroundTexture;
    Texture2D boardTexture;

    Button* returnMainButton;
    Button* emptyBoxButtonArray[3];
    Button* checkedBoxButton;
    static bool diffStateArray[3];

    SlideBar* volumeBar;
    static float volumeRatio;

    static Font gameFont;

    static bool isLoaded; // keep track if its the first time settings loaded

    // Music titleMusic;

    void createDifficultyBlock();
    void createVolumeBlock();
};