#include "core/entity/ball.hpp"
#include "box2d/box2d.h"
#include "raylib.h"
#include <cmath>

Ball::Ball(
    World* world, 
    b2Vec2 position, 
    float radius,
    float friction,
    float restitution
) : world(world), 
    worldId(world->GetWorldId()),
    radius(radius),
    pixelRadius(world->MetersToPixels(radius))
{    
    // create the ball body
    b2BodyDef ballDef = b2DefaultBodyDef();
    ballDef.type = b2_dynamicBody;
    ballDef.position = position;
    ballDef.linearDamping = 0.8f;
    ballDef.angularDamping = 0.5f;
    bodyId = b2CreateBody(worldId, &ballDef);
    
    // create the ball shape
    b2Circle circle;
    circle.center = {0, 0};
    circle.radius = radius;
    
    b2ShapeDef shapeDef = b2DefaultShapeDef();
    shapeDef.density = 0.5f;
    shapeDef.material.friction = friction;
    shapeDef.material.restitution = restitution;
    b2CreateCircleShape(bodyId, &shapeDef, &circle);
}

Ball::~Ball() {
    if (b2Body_IsValid(bodyId)) b2DestroyBody(bodyId);
}

void Ball::Draw(Color ballColour, Color outlineColour, float outlineWidth) {
    b2Vec2 posPixels = world->MetersToPixels(this->Position());
    float angle = this->Angle();
    
    // shadow
    DrawCircle(posPixels.x + 3, posPixels.y + 3, pixelRadius, Fade(BLACK, 0.3f));
    
    // outline and main ball
    DrawCircle(posPixels.x, posPixels.y, pixelRadius + outlineWidth, outlineColour);
    DrawCircle(posPixels.x, posPixels.y, pixelRadius, ballColour);
    
    // center dot
    DrawCircle(posPixels.x, posPixels.y, pixelRadius * 0.2f, ColorBrightness(ballColour, -0.6f));
    
    // rotating chevron pattern
    const int NUM_CHEVRONS = 4;
    const float CHEVRON_DISTANCE = pixelRadius * 0.6f;
    const float ARM_LENGTH = pixelRadius * 0.3f;
    const float ARM_ANGLE = PI / 4.0f;
    Color patternColor = ColorBrightness(ballColour, -0.3f);
    
    for (int i = 0; i < NUM_CHEVRONS; ++i) {
        float chevronAngle = angle + (i * 2.0f * PI / NUM_CHEVRONS);
        
        Vector2 chevronCenter = {
            posPixels.x + cosf(chevronAngle) * CHEVRON_DISTANCE,
            posPixels.y + sinf(chevronAngle) * CHEVRON_DISTANCE
        };
        
        Vector2 leftArm = {
            chevronCenter.x + cosf(chevronAngle - ARM_ANGLE) * ARM_LENGTH,
            chevronCenter.y + sinf(chevronAngle - ARM_ANGLE) * ARM_LENGTH
        };
        
        Vector2 rightArm = {
            chevronCenter.x + cosf(chevronAngle + ARM_ANGLE) * ARM_LENGTH,
            chevronCenter.y + sinf(chevronAngle + ARM_ANGLE) * ARM_LENGTH
        };
        
        DrawLineEx(leftArm, chevronCenter, 3.0f, patternColor);
        DrawLineEx(chevronCenter, rightArm, 3.0f, patternColor);
    }
}