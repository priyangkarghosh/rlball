#pragma once
#include "core/scene/scene.hpp"
#include "raylib/raylib.h"
#include "asset/button.hpp"

class MenuScene : public Scene {
private:

public:
    MenuScene();            
    ~MenuScene();           

    void Load() override;   
    void Update(float deltaTime) override; 
    void Draw() override;   

private:
    Texture2D backgroundTexture;
    Texture2D LogoTexture;
    Texture2D play_button_temp;
    Texture2D settings_button_temp;
    Texture2D exit_button_temp;
    Vector2 titlePosition;
    Button *PlayButton;
    Button *SettingsButton;
    Button *QuitButton;
};