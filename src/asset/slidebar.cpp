#include <iostream>
#include "asset/slidebar.hpp"
#include "asset/button.hpp"

SlideBar::SlideBar(Vector2 slidebarPosition, Vector2 slidebarSize, float inputRatio) {
    position = slidebarPosition;
    size = slidebarSize;

    sliderButton = new Button("include/asset/slide_button.png", {position.x + size.x * inputRatio - 10, position.y - 10}, {20, size.y + 20});

    // create slider frame
    Image frameImage = LoadImage("include/asset/slide_bar_frame.png");

    int imageWidth = size.x + 16;
    int imageHeight = size.y + 2;

    ImageResize(&frameImage, imageWidth, imageHeight);
    frameTexture = LoadTextureFromImage(frameImage);
    UnloadImage(frameImage);
    framePosition = {position.x - 8, position.y - 1};

    longPressed = false; // check if button is still being pressed & dragged (can be out of bounds)
}

SlideBar::~SlideBar(){
    UnloadTexture(frameTexture);
    if (sliderButton)
        delete sliderButton;
}

double SlideBar::getWidth(){
    return size.x;
}

double SlideBar::getHeight(){
    return size.y;
}

Vector2 SlideBar::getPosition(){
    return position;
}

void SlideBar::Draw() {
    sliderTotalLen = size.x;
    sliderCurrLen = (sliderButton->getPosition().x + sliderButton->getWidth()/2) - position.x;

    DrawTextureV(frameTexture, framePosition, WHITE);
    DrawRectangle(position.x, position.y, sliderTotalLen, size.y, DARKBROWN);
    DrawRectangle(position.x, position.y, sliderCurrLen, size.y, YELLOW);
    
    sliderButton->Draw();

    sliderRatio = sliderCurrLen/sliderTotalLen;
    float textDigit = sliderRatio/1 + (sliderRatio>=0.1 ? 1 : 0) + 2; // calculate number of characters in text
    DrawText((std::to_string(static_cast<int>(sliderRatio*100)) + "%").c_str(), position.x + size.x/2 - textDigit/2 * 20, position.y - 90, 50, BLUE);
}

bool SlideBar::isPressed(Vector2 mousePos, bool mousePressed) {
    Rectangle barRect = {position.x, position.y, size.x, size.y};
    Rectangle buttonRect = {sliderButton->getPosition().x, sliderButton->getPosition().y, sliderButton->getWidth(), sliderButton->getHeight()};
    if ((CheckCollisionPointRec(mousePos, barRect) || CheckCollisionPointRec(mousePos, buttonRect)) && mousePressed) {
        longPressed = true;
        return true;
    }
    return false;
}

bool SlideBar::isReleased(bool mouseReleased) {
    if (mouseReleased)
        longPressed = false;
    if (!longPressed)
        return false;
    return true;
}

void SlideBar::updateSlider(Vector2 mousePos) {
    // stops button sliding if its within the bounds of slider, unless its button
    float buttonXPosition = mousePos.x - sliderButton->getWidth()/2;

    // check if out of bounds
    if (buttonXPosition < position.x - sliderButton->getWidth()/2)
        buttonXPosition = position.x - sliderButton->getWidth()/2;
    else if (buttonXPosition > position.x + size.x - sliderButton->getWidth()/2)
        buttonXPosition = position.x + size.x - sliderButton->getWidth()/2;
    
    sliderButton->setPositionAndDraw({buttonXPosition, position.y - 10});
}

bool SlideBar::Hovered(Vector2 mousePos) {
    Rectangle barRect = {position.x, position.y, size.x, size.y};
    Rectangle buttonRect = {sliderButton->getPosition().x, sliderButton->getPosition().y, sliderButton->getWidth(), sliderButton->getHeight()};
    return CheckCollisionPointRec(mousePos, barRect) || CheckCollisionPointRec(mousePos, buttonRect);
}

float SlideBar::getSliderRatio() {
    return sliderRatio;
}
