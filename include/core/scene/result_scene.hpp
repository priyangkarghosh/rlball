#pragma once
#include "raylib.h"
#include "core/scene/Scene.hpp"

class ResultScene : public Scene {
    public:
        ResultScene(int leftScore, int rightScore);
        ~ResultScene();

        void Load() override;
        void Update (float deltaTime) override;
        void Draw() override;

    private:
        int leftScore;
        int rightScore; 
        Texture2D backgroundTexture;   
};