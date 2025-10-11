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

void Ball::Draw(Color ballColour, Color lineColour) {
    b2Vec2 posPixels = world->MetersToPixels(this->Position());
    float angle = this->Angle();
    
    // draw the ball
    DrawCircle(posPixels.x, posPixels.y, pixelRadius, ballColour);
    
    // draw a line to show rotation
    float lineLength = pixelRadius * 0.8f;
    float lineEndX = posPixels.x + cosf(angle) * lineLength;
    float lineEndY = posPixels.y + sinf(angle) * lineLength;
    DrawLine(posPixels.x, posPixels.y, lineEndX, lineEndY, lineColour);
}