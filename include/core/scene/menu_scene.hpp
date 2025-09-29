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
    Vector2 titlePosition;
    Button *PlayButton;
    Button *SettingsButton;
    Button *QuitButton;
};