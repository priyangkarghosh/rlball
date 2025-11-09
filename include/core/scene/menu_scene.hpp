#pragma once
#include "raylib/raylib.h"
#include "core/scene/scene.hpp"
#include "core/scene/game_scene.hpp"
#include "core/scene/settings_scene.hpp"
#include "core/ui/button.hpp"

class MenuScene : public Scene {
public:
    MenuScene();            
    ~MenuScene();           

    void Load() override;   
    void Unload() override;
    void Update(float deltaTime) override; 
    void Draw() override;   
    const char* Name() const { return "MenuScene"; }

private:
    Texture2D backgroundTexture;
    Texture2D LogoTexture;
    Vector2 titlePosition;
    Button *PlayButton;
    Button *SettingsButton;
    Button *QuitButton;
};