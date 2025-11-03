#pragma once
#include "raylib/raylib.h"
#include "core/ui/button.hpp"
#include <string>

class SlideBar {
    public:
        SlideBar(Vector2 slidebarPosition, Vector2 slidebarSize, float inputRatio);
        ~SlideBar();
        double getWidth();
        double getHeight();
        Vector2 getPosition();
        void Draw();
        bool isPressed(Vector2 mousePos, bool mousePressed);
        bool isReleased(bool mousePressed);
        void updateSlider(Vector2 mousePos);
        bool Hovered(Vector2 mousePos);

        float getSliderRatio();
    private:
        Vector2 position;
        Vector2 size;

        Texture2D frameTexture;
        Vector2 framePosition;

        Button* sliderButton;
        float sliderTotalLen;
        float sliderCurrLen;

        float sliderRatio;

        // if button is still being pressed & dragged (can be out of bounds)
        bool longPressed;
};