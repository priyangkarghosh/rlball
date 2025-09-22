#include "box2d/box2d.h"
#include "core/entity/car.hpp"

#define EPSILON 1e-5

Car::Car(
    const b2WorldId worldId, 
    const CarProperties* props, 
    b2Vec2 position, 
    float angle
) : worldId(worldId), props(props) {
    // create the body
    b2BodyDef bodyDef = b2DefaultBodyDef();
    bodyDef.type = b2_dynamicBody;
    bodyDef.position = position;
    bodyDef.rotation = b2MakeRot(angle);
    bodyDef.angularDamping = props->angularDamping;
    bodyDef.linearDamping = props->linearDamping;
    bodyId = b2CreateBody(worldId, &bodyDef);
    
    // create the hitbox
    b2Polygon hitbox = b2MakeBox(props->width / 2.0f, props->height / 2.0f);
    b2ShapeDef shapeDef = b2DefaultShapeDef();
    shapeDef.density = props->density;
    shapeDef.material.friction = props->friction;
    shapeDef.material.restitution = props->restitution;
    b2CreatePolygonShape(bodyId, &shapeDef, &hitbox);
    
    // initialize state
    currentTraction = props->defaultTraction;
    currentBoost = props->maxBoostAmount;
}

// **THIS SHOULD ONLY BE CALLED FROM THE 'FixedUpdate' METHOD
// -> IT SHOULD BE IN CONJUNCTION WITH THE PHYSICS UPDATE
void Car::Update(float deltaTime) {
    // reset the velocities from last frame
    ApplyTraction();

    // update car using player inputs
    UpdateDriving(deltaTime);
    UpdateSteering();
    if (boostActive && currentBoost > 0)
        ApplyBoost(deltaTime);

    // make sure the car isn't violating any constraints
    LimitSpeed();
}

b2Vec2 Car::GetForwardVelocity() {
    b2Vec2 normal = b2Body_GetWorldVector(bodyId, (b2Vec2){0, -1});
    float speed = b2Dot(normal, b2Body_GetLinearVelocity(bodyId));
    return (b2Vec2){normal.x * speed, normal.y * speed};
}

b2Vec2 Car::GetLateralVelocity() { 
    b2Vec2 normal = b2Body_GetWorldVector(bodyId, (b2Vec2){1, 0});
    float speed = b2Dot(normal, b2Body_GetLinearVelocity(bodyId));
    return (b2Vec2){normal.x * speed, normal.y * speed};
}

// internal methods
void Car::ApplyTraction() {
    b2Vec2 lateralVelocity = this->GetLateralVelocity();
    float mass = b2Body_GetMass(bodyId);

    b2Vec2 impulse = {
        -lateralVelocity.x * mass * currentTraction,
        -lateralVelocity.y * mass * currentTraction
    };
    
    float impulseSquared = b2LengthSquared(impulse);
    float maxImpulseSquared = props->maxLateralImpulse * props->maxLateralImpulse;
    if (impulseSquared > maxImpulseSquared) {
        float scalar = maxImpulseSquared / impulseSquared;
        impulse.x *= scalar;
        impulse.y *= scalar;
    }
    
    b2Body_ApplyLinearImpulseToCenter(bodyId, impulse, true);
}

void Car::UpdateDriving(float deltaTime) {
    // if there's no input the car should be braking
    if (std::abs(driveInput) < EPSILON) {
        b2Vec2 velocity = b2Body_GetLinearVelocity(bodyId);
        b2Vec2 brakingForce = {
            -velocity.x * props->brakeForce,
            -velocity.y * props->brakeForce
        };
        b2Body_ApplyForceToCenter(bodyId, brakingForce, true);
        return;
    }
    
    // get forward direction
    b2Vec2 forwardNormal = b2Body_GetWorldVector(bodyId, (b2Vec2){0, -1});
    float driveForce = driveInput > 0 ? props->maxDriveForce : props->maxDriveForce * props->reverseDriveForceMultiplier; 
    
    // apply driving force
    float scalar = driveForce * driveInput;
    b2Vec2 force = { forwardNormal.x * scalar, forwardNormal.y * scalar };
    b2Body_ApplyForceToCenter(bodyId, force, true);
}

void Car::UpdateSteering() {
    // if there's no input the car should be going straight
    if (std::abs(steerInput) < 0.01f) {
        b2Body_SetAngularVelocity(bodyId, 0);
        return;
    }

    // check if the car is going fast enough to start turning
    b2Vec2 forwardVelocity = GetForwardVelocity();
    float speed = b2Length(forwardVelocity);
    if (speed < props->minSpeedToTurn) return;
    
    // get how fast the car should be steering
    b2Vec2 currentForwardNormal = b2Body_GetWorldVector(bodyId, (b2Vec2){0, -1});
    float forwardSpeed = b2Dot(currentForwardNormal, b2Body_GetLinearVelocity(bodyId));
    float steerAmount = steerInput;
    
    // if the car is going faster, decrease how much the car can steer
    if (speed > props->maxForwardSpeed * 0.8f) steerAmount *= props->highSpeedSteerReduction;

    // if car is reversing
    if (forwardSpeed < 0) steerAmount = -steerAmount;
    
    // if car is drifting
    if (driftActive) steerAmount *= props->powerslideSteerMultiplier;
    
    // set angular velocity
    float desiredAngularVelocity = steerAmount * props->steerSpeed;
    b2Body_SetAngularVelocity(bodyId, desiredAngularVelocity);
}

void Car::ApplyBoost(float deltaTime) {
    if (currentBoost <= 0) {
        isBoosting = false;
        return;
    }
    
    isBoosting = true;
    currentBoost -= props->boostConsumptionRate * deltaTime;
    currentBoost = std::max(0.0f, currentBoost);
    
    if (driveInput > 0) {
        b2Vec2 currentForwardNormal = b2Body_GetWorldVector(bodyId, (b2Vec2){0, -1});
        b2Vec2 boostForceVec = {
            currentForwardNormal.x * props->boostForce,
            currentForwardNormal.y * props->boostForce
        };
        b2Body_ApplyForceToCenter(bodyId, boostForceVec, true);
    }
}

void Car::LimitSpeed() {
    b2Vec2 velocity = b2Body_GetLinearVelocity(bodyId);
    float speed = b2Length(velocity);
    
    float currentMaxSpeed = isBoosting ? props->boostMaxSpeed : props->maxForwardSpeed;
    if (speed > currentMaxSpeed) {
        velocity.x *= currentMaxSpeed / speed;
        velocity.y *= currentMaxSpeed / speed;
        b2Body_SetLinearVelocity(bodyId, velocity);
    }
}
