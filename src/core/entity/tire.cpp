#include "stdio.h"
#include "box2d/box2d.h"
#include "core/entity/tire.hpp"
#include "core/entity/car_properties.hpp"
#include <cmath>

#define EPSILON 1e-5f

Tire::Tire(
    const b2WorldId worldId,
    b2Vec2 position, 
    float angle,
    float width, 
    float height,
    bool steerable
) : worldId(worldId),
    steerable(steerable)
{
    // create dynamic body
    b2BodyDef bodyDef = b2DefaultBodyDef();
    bodyDef.type = b2_dynamicBody;
    bodyDef.position = position;
    bodyDef.rotation = b2MakeRot(angle);
    this->bodyId = b2CreateBody(worldId, &bodyDef);
   
    // create tire shape
    b2Polygon hitbox = b2MakeBox(width / 2.0f, height / 2.0f);
    b2ShapeDef shapeDef = b2DefaultShapeDef();
    b2CreatePolygonShape(bodyId, &shapeDef, &hitbox);
}

void Tire::Update(float deltaTime, float driveInput, bool isBoosting, const CarProperties& props) {
    // get direction vectors
    b2Vec2 forwardNormal = b2Body_GetWorldVector(bodyId, (b2Vec2){0, 1});
    b2Vec2 lateralNormal = b2Body_GetWorldVector(bodyId, (b2Vec2){1, 0});
    
    // determine target velocity
    float targetSpeed = 0.0f;
    if (fabs(driveInput) > EPSILON) {
        targetSpeed = props.maxSpeed * ((driveInput > 0.0f) ? 1.0 : -props.reverseSpeedMultiplier);
        if (isBoosting) targetSpeed += props.boostSpeedAdjustment;
    }
    
    // set velocity directly in forward direction
    b2Vec2 desiredVelocity = b2MulSV(targetSpeed, forwardNormal);
    b2Body_SetLinearVelocity(bodyId, desiredVelocity);
    
    // kill angular velocity
    b2Body_SetAngularVelocity(bodyId, 0.0f);
}