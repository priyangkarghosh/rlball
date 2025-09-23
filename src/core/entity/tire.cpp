#include "stdio.h"
#include "box2d/box2d.h"
#include "core/entity/tire.hpp"
#include "core/entity/car_properties.hpp"
#include <cmath>

#define EPSILON 1e-5f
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
    this->bodyId = b2CreateBody(worldId, &bodyDef);
   
    // create tire shape
    b2Polygon hitbox = b2MakeBox(width / 2.0f, height / 2.0f);
    b2ShapeDef shapeDef = b2DefaultShapeDef();
    b2CreatePolygonShape(bodyId, &shapeDef, &hitbox);
}

void Tire::Update(float driveInput, bool isDrifting, bool isBoosting, CarProperties* props) {
    this->UpdateTargetSpeed(driveInput, isBoosting, props);
    this->UpdateTraction(isDrifting, props);
    this->UpdateDrive(driveInput, isDrifting, isBoosting, props);
}

void Tire::UpdateTargetSpeed(float driveInput, bool isBoosting, CarProperties* props) {
    // if no input, the car should be coming to a stop
    if (fabs(driveInput) < EPSILON) targetSpeed = 0.0;

    // if the car is driving forward, boosting adds to what its currently doing
    else if (driveInput > 0.0) { 
        this->targetSpeed = props->maxForwardSpeed;
        if (isBoosting) this->targetSpeed += props->boostingSpeedAdjustment;
    } 

    // if going backwards, boosting negates the reversing
    else {
        this->targetSpeed = isBoosting ? 
            props->boostingSpeedAdjustment : 
            props->maxBackwardSpeed;
    }
}

// update methods
void Tire::UpdateTraction(bool isDrifting, CarProperties* props) {
    // velocity calculations
    b2Vec2 linearVelocity = b2Body_GetLinearVelocity(bodyId);

    b2Vec2 forwardNormal = b2Body_GetWorldVector(bodyId, (b2Vec2){0, 1});
    float forwardSpeed = b2Dot(forwardNormal, linearVelocity);
    b2Vec2 forwardVelocity = b2MulSV(forwardSpeed, forwardNormal);
   
    b2Vec2 lateralNormal = b2Body_GetWorldVector(bodyId, (b2Vec2){1, 0});
    float lateralSpeed = b2Dot(lateralNormal, linearVelocity);
    b2Vec2 lateralVelocity = b2MulSV(lateralSpeed, lateralNormal);
   
    // calculate slip angle
    float slipAngle = 0.0f;
    float linearSpeed = b2Length(linearVelocity);
    if (linearSpeed > EPSILON) {
        b2Vec2 normalizedVelocity = b2MulSV(1.0f / linearSpeed, linearVelocity);
        float dot = b2Dot(forwardNormal, normalizedVelocity);
        float cross = b2Cross(forwardNormal, normalizedVelocity);
        slipAngle = atan2f(cross, dot);
    }
    
    // calculate traction based off of speed and target speed
    // -> target speed should already be calculated
    float speedRatio = 1.0f;
    if (fabsf(this->targetSpeed) > EPSILON)
        speedRatio = fmin(linearSpeed / fabsf(this->targetSpeed), 1.0f);
    float slipRatio = fmin(fabsf(slipAngle) / (B2_PI * 0.25f), 1.0f);

    // calculate traction multiplier
    float traction;
    if (isDrifting) {
        // since the car is drifting, maintain some slip
        traction = props->driftTraction;
        traction += (1.0f - props->driftTraction) * (1.0f - slipRatio) * 0.3f;
        traction *= (0.5f + 0.5f * speedRatio);
    } 
    
    else {
        // high traction at low slip, decreasing with slip angle
        if (slipRatio < 0.1f) traction = props->defaultTraction;
        else if (slipRatio < 0.3f) {
            float t = (slipRatio - 0.1f) / 0.2f;
            traction = props->defaultTraction * (1.0f - t * 0.3f);
        } 
        else traction = props->defaultTraction * 0.7f * (1.0f - slipRatio * 0.5f);
    }
    
    // apply lateral impulse with calculated traction
    float bodyMass = b2Body_GetMass(bodyId);
    b2Vec2 impulse = b2MulSV(-bodyMass, lateralVelocity);
    float impulseMagnitude = b2Length(impulse);
    
    // scale impulse based on traction
    float maxLateralImpulse = traction * props->maxLateralImpulse;
    if (impulseMagnitude > maxLateralImpulse && impulseMagnitude > EPSILON)
        impulse = b2MulSV(maxLateralImpulse / impulseMagnitude, impulse);
    
    // apply the lateral impulse
    b2Body_ApplyLinearImpulseToCenter(bodyId, impulse, true);
   
    // apply angular damping based off whether the tire is drifting
    float angularDamping = props->angularDecay * (
        isDrifting ? props->driftTraction : props->defaultTraction
    );
    b2Body_ApplyAngularImpulse(
        bodyId,
        angularDamping * b2Body_GetRotationalInertia(bodyId) * b2Body_GetAngularVelocity(bodyId),
        true
    );
   
    // apply drag force
    float dragMultiplier = isDrifting ? props->driftTraction : props->defaultTraction;
    b2Vec2 dragForce = b2MulSV(DRAG_COEFFICIENT * dragMultiplier, forwardVelocity);
    
    // add lateral drag when drifting
    if (isDrifting && fabsf(lateralSpeed) > EPSILON) {
        float lateralDragCoeff = DRAG_COEFFICIENT * 0.5f;
        b2Vec2 lateralDrag = b2MulSV(
            lateralDragCoeff * fabsf(lateralSpeed), 
            b2Normalize(b2Neg(lateralVelocity))
        );
        dragForce = b2Add(dragForce, lateralDrag);
    }
    
    b2Body_ApplyForceToCenter(bodyId, dragForce, true);
}

void Tire::UpdateDrive(float driveInput, bool isDrifting, bool isBoosting, CarProperties* props) {
    // get velocity information
    b2Vec2 linearVelocity = b2Body_GetLinearVelocity(bodyId);
    float totalSpeed = b2Length(linearVelocity);

    b2Vec2 forwardNormal = b2Body_GetWorldVector(bodyId, (b2Vec2){0, 1});
    float forwardSpeed = b2Dot(forwardNormal, linearVelocity);
    
    // don't apply force if we're already close enough to desired speed
    float speedDiff = this->targetSpeed - forwardSpeed;
    if (fabs(speedDiff) < EPSILON) return;
    
    // calculate proportional force based on speed difference
    float force = speedDiff * props->maxDriveForce / fabs(this->targetSpeed);
    if (force > props->maxDriveForce) force = props->maxDriveForce;
    else if (force < -props->maxDriveForce) force = -props->maxDriveForce;
    
    // apply the force
    b2Vec2 forceVector = b2MulSV(force, forwardNormal);
    b2Body_ApplyForceToCenter(bodyId, forceVector, true);
    
    // if (isDrifting) {
    //     // make sure we don't lose momentum while drifting
    //     b2Vec2 newLinearVelocity = b2Body_GetLinearVelocity(bodyId);
    //     float newSpeed = b2Length(newLinearVelocity);
    //     if (newSpeed < totalSpeed) {
    //         // add a compensation force to maintain speed
    //         float speedLoss = (totalSpeed - newSpeed) * 0.85f;
    //         b2Vec2 currentDir = b2Normalize(newLinearVelocity);
    //         float compensationForce = speedLoss * props->maxDriveForce / props->maxForwardSpeed;
    //         b2Vec2 boostVector = b2MulSV(compensationForce, currentDir);
    //         b2Body_ApplyForceToCenter(bodyId, boostVector, true);
    //     }
    // }
}