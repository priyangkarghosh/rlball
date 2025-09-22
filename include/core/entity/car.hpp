#pragma once

#include "box2d/box2d.h"

struct CarProperties {
    // acceleration + decceleration
    float maxForwardSpeed = 120.0f;
    float maxBackwardSpeed = -80.0f;
    float maxDriveForce = 800.0f;
    float reverseDriveForceMultiplier = 0.7f;
    float brakeForce = 3.0f;
    
    // boost properties
    float boostForce = 1600.0f;
    float boostMaxSpeedMultipler = 1.4f; // boosting only pushes forward
    float maxBoostAmount = 100.0f;
    float boostConsumptionRate = 33.33f;
    
    // steering
    float steerSpeed = 5.5f;
    float minSpeedToTurn = 0.5f; // car shouldnt be able to turn without moving
    float highSpeedSteerReduction = 1.3f; // when the car is moving at a high speed, it shouldnt be able to turn as well
    float powerslideSteerMultiplier = 1.5f; // when the car is drifting, it should turn better
    
    // physics properties
    float angularDamping = 5.0f;
    float linearDamping = 0.5f;
    
    // traction
    float maxLateralImpulse = 10.0f;
    float defaultTraction = 0.95f;
    float driftTraction = 0.3f;
    
    // collision shape
    float width = 2.0f;
    float height = 1.0f;
    float density = 1.0f;
    float friction = 0.3f;
    float restitution = 0.2f;
    
    // factory presets
    static CarProperties Default() {
        CarProperties props;
        return props;
    }
};

class Car {
private:
    // physics bodies
    b2BodyId bodyId;
    const b2WorldId worldId;

    // car properties
    const CarProperties* props;
   
    // car state
    float currentBoost;
    float currentTraction;
    bool isBoosting = false;
    
    // input state
    float driveInput = 0.0f;
    float steerInput = 0.0f;
    bool boostActive = false;
    bool handbrakeActive = false;

    // internal update methods
    void ApplyTraction();
    void UpdateDriving(float deltaTime);
    void UpdateSteering();
    void ApplyBoost(float deltaTime);
    void LimitSpeed();

public:
    Car(
        const b2WorldId worldId, 
        const CarProperties* props, 
        b2Vec2 position, 
        float angle=0.0f
    );

    void Update(float deltaTime);
    b2Vec2 GetForwardVelocity();
    b2Vec2 GetLateralVelocity();
};
