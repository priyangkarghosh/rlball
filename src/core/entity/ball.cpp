#include "core/entity/ball.hpp"

Ball::Ball(
    World& world, 
    b2Vec2 position, 
    float radius,
    float friction,
    float restitution,
    bool enablePreSolveEvents
) : Entity(world), 
    radius(radius),
    pixelRadius(world.MetersToPixels(radius))
{    
    // create the ball body
    b2BodyDef ballDef = b2DefaultBodyDef();
    ballDef.type = b2_dynamicBody;
    ballDef.position = position;
    ballDef.linearDamping = 0.8f;
    ballDef.angularDamping = 0.5f;
    bodyId = b2CreateBody(world.GetWorldId(), &ballDef);
    
    // create the ball shape
    b2Circle circle;
    circle.center = {0, 0};
    circle.radius = radius;
    
    b2ShapeDef shapeDef = b2DefaultShapeDef();
    shapeDef.density = 0.5f;
    shapeDef.material.friction = friction;
    shapeDef.material.restitution = restitution;
    shapeDef.enablePreSolveEvents = enablePreSolveEvents;
    b2CreateCircleShape(bodyId, &shapeDef, &circle);

    // set user data
    SetBodyUserData();
}

Ball::~Ball() {
    if (b2Body_IsValid(bodyId)) b2DestroyBody(bodyId);
}

void Ball::Draw(const RenderStyle& style) {
    b2Vec2 posPixels = world.MetersToPixels(this->Position());
    float angle = this->Angle();
    
    Color ballColour = style.ballColour;
    Color outlineColour = style.ballOutlineColour;
    Color patternColor = style.ballPatternColour;
    
    // shadow
    DrawCircle(
        posPixels.x + style.shadowOffset.x, 
        posPixels.y + style.shadowOffset.y, 
        pixelRadius, 
        style.shadowColour
    );
    
    // outline and main ball
    DrawCircle(posPixels.x, posPixels.y, pixelRadius + style.ballOutlineWidth, outlineColour);
    DrawCircle(posPixels.x, posPixels.y, pixelRadius, ballColour);
    
    // center dot
    DrawCircle(
        posPixels.x, 
        posPixels.y, 
        pixelRadius * style.ballCenterDotSize, 
        ColorBrightness(ballColour, -0.6f)
    );
    
    // rotating chevron pattern
    const float CHEVRON_DISTANCE = pixelRadius * style.ballChevronDistance;
    const float ARM_LENGTH = pixelRadius * style.ballChevronArmLength;
    const float ARM_ANGLE = PI / 4.0f;
    
    for (int i = 0; i < style.ballChevronCount; ++i) {
        float chevronAngle = angle + (i * 2.0f * PI / style.ballChevronCount);
        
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
        
        DrawLineEx(leftArm, chevronCenter, style.ballChevronThickness, patternColor);
        DrawLineEx(chevronCenter, rightArm, style.ballChevronThickness, patternColor);
    }
}