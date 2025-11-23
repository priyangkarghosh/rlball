#pragma once
#include "raylib.h"
#include "core/scene/Scene.hpp"
#include "core/ui/button.hpp"
#include <memory>

class ResultScene : public Scene {
    public:
        ResultScene(int leftScore, int rightScore);
        //~ResultScene();
        void Unload() override;
        void Load() override;
        void Update (float deltaTime) override;
        void Draw() override;

    private:
        int leftScore;
        int rightScore; 
        Texture2D backgroundTexture;   
        Texture2D winTexture;
        Texture2D retryButtonTemp;
        Vector2 resultPosition;
        std::unique_ptr<Button> retryButton;
        std::unique_ptr<Button> homeButton;
};