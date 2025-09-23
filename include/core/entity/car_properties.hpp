#pragma once
#include <vector>
#include "box2d/box2d.h"

struct CarShape {
    std::vector<b2Vec2> vertices;
    std::vector<b2Vec2> tirePositions;
   
    static CarShape Default() {
        return CarShape{
            .vertices = {
                {-0.15f,  0.4f},  // front left
                { 0.15f,  0.4f},  // front right
                { 0.2f, -0.5f},  // rear right
                {-0.2f, -0.5f},  // rear left
            },
            .tirePositions = {
                {-0.25f,  0.3f},  // front left
                { 0.25f,  0.3f},  // front right
                {-0.3f, -0.4f},  // rear left
                { 0.3f, -0.4f},  // rear right
            }
        };
    }
};

// PROPERTIES SHOULD ALL BE IN B2D UNITS
struct CarProperties {
    // acceleration + deceleration
    float maxForwardSpeed = 4.0f;
    float maxBackwardSpeed = -3.0f;
    float boostingSpeedAdjustment = 7.0f;

    float maxDriveForce = 8.0f;
    float maintenanceThrustMultiplier = 0.3f;
   
    // boost properties
    float boostMaxSpeed = 9.0f;
    float maxBoostAmount = 100.0f;
    float boostConsumptionRate = 20.0f;
   
    // steering
    float maxSteerAngle = 70.0f;
    float maxDriftSteerAngle = 130.0f;

    float steerTorque = 1000.0f;
    float steerSpeed = 8.0f;
    float highSpeedSteerReduction = 0.7f;
    float powerslideSteerMultiplier = 1.3f;
   
    // physics properties
    float density = 1.0f;
    float friction = 0.05f;
    float restitution = 0.2f;
   
    // traction
    float angularDecay = -0.25f;
    float maxLateralImpulse = 3.0f;
    float defaultTraction = 0.98f;
    float driftTraction = 0.35f;
   
    // car shape and tire positions
    CarShape shape = CarShape::Default();
   
    // tire dimensions
    float tireWidth = 0.1f;
    float tireHeight = 0.15f;
   
    // presets
    static CarProperties Default() {
        return CarProperties{};
    }
};