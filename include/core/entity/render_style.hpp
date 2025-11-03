#pragma once
#include "raylib/raylib.h"

struct RenderStyle {
    Color fieldColor = {82, 112, 70, 255};
    Color wallColor = {30, 30, 35, 255};
    Color goalFrameColor = {20, 20, 25, 255};
    Color lineColor = {255, 255, 255, 200};
    Color accentColor = {255, 200, 0, 255};
    
    float lineThickness = 2.0f;
    float thickLineThickness = 3.5f;
    float centerSpotRadius = 5.0f;
    float centerCircleRadius = 1.5f; // meters
    float goalLineWidth = 8.0f;
    
    float goalBoxWidth = 2.5f;  // meters
    float goalBoxHeight = 4.5f; // meters
};