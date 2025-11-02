#pragma once
#include "raylib/raylib.h"

class Button {
    public:
        Button(const char* imagePath, Vector2 imagePosition, float scale);
        Button(const char* imagePath, Vector2 imagePosition, Vector2 imageSize);
        ~Button();
        float getWidth();
        float getHeight();
        Vector2 getPosition();
        void Draw();
        void Draw(Vector2 mousePos);
        void setPositionAndDraw(Vector2 imagePosition);
        bool isPressed(Vector2 mousePos, bool mousePressed);
        bool Hovered(Vector2 mousePos);
    private:
        Texture2D texture;
        Vector2 position;
};