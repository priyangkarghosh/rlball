#pragma once
#include "raylib/raylib.h"
#include "core/scene/scene.hpp"
#include "core/scene/game_scene.hpp"
#include "core/scene/settings_scene.hpp"
#include "core/ui/button.hpp"
#include <memory>

class MenuScene : public Scene {
public:
    MenuScene();            
    // ~MenuScene();           

    void Load() override;   
    void Unload() override;
    void Update(float deltaTime) override; 
    void Draw() override;   
    const char* Name() const { return "MenuScene"; }

private:
    Texture2D backgroundTexture;
    Texture2D logoTexture;
    Vector2 titlePosition;
    std::unique_ptr<Button> playButton;
    std::unique_ptr<Button> settingsButton;
    std::unique_ptr<Button> quitButton;
};