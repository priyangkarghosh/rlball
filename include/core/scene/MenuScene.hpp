#pragma once
#include "core/scene/Scene.hpp"
#include "raylib/raylib.h"
#include "asset/button.hpp"

class MenuScene : public Scene {
public:
    MenuScene();            
    ~MenuScene();           

    void Load() override;   
    void Update() override; 
    void Draw() override;   

private:
    Texture2D backgroundTexture;
    Texture2D LogoTexture;
    Vector2 titlePosition;
    Button *PlayButton;
    Button *SettingsButton;
    Button *QuitButton;
};