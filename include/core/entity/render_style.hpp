#pragma once
#include "raylib/raylib.h"

struct RenderStyle {
    // team colours
    Color teamA = RED;
    Color teamB = BLUE;
    
    // arena colours
    Color fieldColour = {82, 112, 70, 255};
    Color wallColour = {30, 30, 35, 255};
    Color goalFrameColour = {20, 20, 25, 255};
    
    // field marking colours
    Color lineColour = {255, 255, 255, 200};
    Color accentColour = {255, 200, 0, 255};
    
    // ball colours
    Color ballColour = {245, 245, 245, 255};
    Color ballOutlineColour = BLACK;
    Color ballPatternColour = {200, 200, 200, 255};
    
    // tire colours
    Color tireColour = {40, 40, 40, 255};
    Color tireHighlightColour = {80, 80, 80, 255};
    
    // shadow properties
    Color shadowColour = Fade(BLACK, 0.3f);
    Vector2 shadowOffset = {2.0f, 2.0f};
    float tireShadowAlpha = 0.35f;
    
    // outline properties
    Color outlineColour = BLACK;
    float carOutlineWidth = 2.0f;
    float ballOutlineWidth = 2.5f;
    float tireOutlineWidth = 1.5f;
    
    // field marking dimensions
    float lineThickness = 2.0f;
    float thickLineThickness = 3.5f;
    float centerSpotRadius = 5.0f;
    float centerCircleRadius = 1.5f; // meters
    float goalLineWidth = 8.0f;
    float goalBoxWidth = 2.5f;  // meters
    float goalBoxHeight = 4.5f; // meters
    
    // visual style options
    bool deriveTireColourFromBody = true;
    float tireColourDarkenAmount = -0.85f;
    bool showTireHighlights = true;
    float goalInteriorAlpha = 0.3f;
    
    // ball pattern
    int ballChevronCount = 4;
    float ballChevronDistance = 0.6f;  // ratio of radius
    float ballChevronArmLength = 0.3f; // ratio of radius
    float ballChevronThickness = 3.0f;
    float ballCenterDotSize = 0.2f;    // ratio of radius
};