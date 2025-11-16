#pragma once
#include <vector>
#include "box2d/box2d.h"

struct TireConfig {
    b2Vec2 position;
    bool steerable;
};

struct CarShape {
    std::vector<b2Vec2> vertices;
    std::vector<TireConfig> tireConfigs;
   
    static CarShape Default() {
        return CarShape{
            .vertices = {
                {-0.15f,  0.4f},  // front left
                { 0.15f,  0.4f},  // front right
                { 0.2f, -0.5f},  // rear right
                {-0.2f, -0.5f},  // rear left
            },
            
            .tireConfigs = {
                {{-0.25f,  0.25f}, true},  // front left
                {{0.25f,  0.25f}, true},  // front right
                {{-0.3f, -0.4f}, false},  // rear left
                {{0.3f, -0.4f}, false}  // rear right
            }
        };
    }
};

struct CarProperties {
    // speed
    float maxSpeed = 5.0f;
    float reverseSpeedMultiplier = 0.5f;
    float boostSpeedAdjustment = 5.0f;
   
    // boost
    float maxBoostAmount = 100.0f;
    float boostConsumptionRate = 43.0f;
    float boostRegenerationRate = 15.0f;
    float boostRegenDelay = 1.75f; // seconds
   
    // steering (degrees)
    float maxSteerAngle = 42.0f;
   
    // physics
    float density = 1.0f;
    float restitution = 0.1f;
   
    // shape
    CarShape shape = CarShape::Default();
    float tireWidth = 0.1f;
    float tireHeight = 0.15f;

    static CarProperties Default() {
        return CarProperties{};
    }
};