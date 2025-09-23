#pragma once
#include <vector>
#include "box2d/box2d.h"

struct CarShape {
    std::vector<b2Vec2> vertices;
    std::vector<b2Vec2> tirePositions;
   
    static CarShape Default() {
        return CarShape{
            .vertices = {
                {-0.2f,  0.5f},   // front left
                { 0.2f,  0.5f},  // front right
                { 0.2f, -0.5f},  // rear right
                {-0.2f, -0.5f},  // rear left
            },
            .tirePositions = {
                {-0.3f,  0.4f},  // front left
                { 0.3f,  0.4f},  // front right
                {-0.3f, -0.4f},  // rear left
                { 0.3f, -0.4f},  // rear right
            }
        };
    }
};

// PROPERTIES SHOULD ALL BE IN B2D UNITS
struct CarProperties {
    // acceleration + deceleration
    float maxForwardSpeed = 6.0f;
    float maxBackwardSpeed = -4.0f;
    float maxDriveForce = 4.0f;
    float reverseDriveForceMultiplier = 0.7f;
    float brakeForce = 0.5f;
   
    // boost properties
    float boostForce = 120.0f;
    float boostMaxSpeed = 9.0f;
    float maxBoostAmount = 100.0f;
    float boostConsumptionRate = 20.0f;
   
    // steering
    float maxSteerAngle = 20.0f;
    float steerTorque = 1000.0f;
    float steerSpeed = 8.0f;
    float minSpeedToTurn = 0.2f;
    float highSpeedSteerReduction = 0.7f;
    float powerslideSteerMultiplier = 1.3f;
   
    // physics properties
    float density = 1.0f;
    float friction = 0.3f;
    float restitution = 0.2f;
    float angularDamping = 4.0f;
    float linearDamping = 1.2f;
   
    // traction
    float maxLateralImpulse = 3.0f;
    float defaultTraction = 0.9f;
    float driftTraction = 0.4f;
   
    // car shape and tire positions
    CarShape shape = CarShape::Default();
   
    // tire dimensions
    float tireWidth = 0.08f;
    float tireHeight = 0.12f;
   
    // presets
    static CarProperties Default() {
        return CarProperties{};
    }
};