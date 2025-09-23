#include "stdio.h"
#include "box2d/box2d.h"
#include "core/entity/tire.hpp"
#include "core/entity/car_properties.hpp"
#include <cmath>

#define EPSILON 1e-5f
#define ANGULAR_IMPULSE_DECAY -0.1f
#define DRAG_COEFFICIENT -0.25f

Tire::Tire(
    const b2WorldId worldId,
    b2Vec2 position, float angle,
    float width, float height
) : worldId(worldId) {
    // create dynamic body
    b2BodyDef bodyDef = b2DefaultBodyDef();
    bodyDef.type = b2_dynamicBody;
    bodyDef.position = position;
    bodyDef.rotation = b2MakeRot(angle);
    bodyId = b2CreateBody(worldId, &bodyDef);
    
    // create tire shape
    b2Polygon hitbox = b2MakeBox(width / 2.0f, height / 2.0f);
    b2ShapeDef shapeDef = b2DefaultShapeDef();
    b2CreatePolygonShape(bodyId, &shapeDef, &hitbox);
}

// update methods
void Tire::UpdateTraction(bool isDrifting, CarProperties* props) {
    // velocity calculations
    b2Vec2 linearVelocity = b2Body_GetLinearVelocity(bodyId);

    b2Vec2 forwardNormal = b2Body_GetWorldVector(bodyId, (b2Vec2){0, 1});
    float forwardDot = b2Dot(forwardNormal, linearVelocity);
    b2Vec2 forwardVelocity = b2MulSV(forwardDot, forwardNormal);
    
    b2Vec2 lateralNormal = b2Body_GetWorldVector(bodyId, (b2Vec2){1, 0});
    float lateralDot = b2Dot(lateralNormal, linearVelocity);
    b2Vec2 lateralVelocity = b2MulSV(lateralDot, lateralNormal);
    
    // cancel out lateral velocity
    float bodyMass = b2Body_GetMass(bodyId);
    b2Vec2 impulse = b2MulSV(bodyMass, b2Neg(lateralVelocity));
    float impulseMagnitude = b2Length(impulse);

    float maxLateralImpulse = isDrifting 
        ? props->driftTraction * props->maxLateralImpulse 
         : props->maxLateralImpulse;
    if (impulseMagnitude > maxLateralImpulse)
         impulse = b2MulSV(maxLateralImpulse / impulseMagnitude, impulse);
    b2Body_ApplyLinearImpulseToCenter(bodyId, impulse, true);
    
    // cancel out angular velocity
    b2Body_ApplyAngularImpulse(
        bodyId, 
        ANGULAR_IMPULSE_DECAY * b2Body_GetRotationalInertia(bodyId) * b2Body_GetAngularVelocity(bodyId), 
        true
    );
    
    // add drag to forward velocity
    b2Vec2 dragForce = b2MulSV(DRAG_COEFFICIENT, forwardVelocity);
    b2Body_ApplyForceToCenter(bodyId, dragForce, true);
}

void Tire::UpdateDrive(float driveInput, CarProperties* props) {
    // calculate current forward speed
    b2Vec2 forwardNormal = b2Body_GetWorldVector(bodyId, (b2Vec2){0, 1});
    float currentSpeed = b2Dot(forwardNormal, b2Body_GetLinearVelocity(bodyId));
   
    // find desired speed based on input direction
    float desiredSpeed;
    if (fabs(driveInput) < EPSILON) desiredSpeed = 0.0;
    else if (driveInput > 0) desiredSpeed = props->maxForwardSpeed;
    else desiredSpeed = props->maxBackwardSpeed;  // negative for backward
   
    float speedDiff = desiredSpeed - currentSpeed;
    
    // don't apply force if we're already close enough to desired speed
    if (fabs(speedDiff) < EPSILON) return;
   
    // calculate proportional force based on speed difference to prevent oscillations
    float force = speedDiff * props->maxDriveForce / props->maxForwardSpeed;
    
    // clamp force to maximum limits
    if (force > props->maxDriveForce) force = props->maxDriveForce;
    else if (force < -props->maxDriveForce) force = -props->maxDriveForce;
   
    // apply the force
    b2Vec2 forceVector = b2MulSV(force, forwardNormal);
    b2Body_ApplyForceToCenter(bodyId, forceVector, true);
}