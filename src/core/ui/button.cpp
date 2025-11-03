#include "core/ui/button.hpp"

Button::Button(const char *imagePath, Vector2 imagePosition, float scale) {
    Image image = LoadImage(imagePath);

    int imageWidth = static_cast<int>(image.width * scale);
    int imageHeight = static_cast<int>(image.height * scale);

    ImageResize(&image, imageWidth, imageHeight);
    texture = LoadTextureFromImage(image);
    UnloadImage(image);
    position = imagePosition;
}

Button::Button(const char* imagePath, Vector2 imagePosition, Vector2 imageSize) {
    Image image = LoadImage(imagePath);

    int imageWidth = imageSize.x;
    int imageHeight = imageSize.y;

    ImageResize(&image, imageWidth, imageHeight);
    texture = LoadTextureFromImage(image);
    UnloadImage(image);
    position = imagePosition;
}

Button::~Button(){
    UnloadTexture(texture);
}

float Button::getWidth(){
    return texture.width;
}

float Button::getHeight(){
    return texture.height;
}

Vector2 Button::getPosition(){
    return position;
}

void Button::Draw() {
    DrawTextureV(texture, position, WHITE);
}

void Button::setPositionAndDraw(Vector2 imagePosition) {
    position = imagePosition;
    DrawTextureV(texture, position, WHITE);
}

bool Button::isPressed(Vector2 mousePos, bool mousePressed) {
    Rectangle rect = {position.x, position.y, static_cast<float>(texture.width), static_cast<float>(texture.height)};
    if(CheckCollisionPointRec(mousePos, rect) && mousePressed)
        return true;
    return false;
}

bool Button::Hovered(Vector2 mousePos) {
    Rectangle rect = {position.x, position.y, (float)(texture.width), static_cast<float>(texture.height)};
    return CheckCollisionPointRec(mousePos, rect);
}