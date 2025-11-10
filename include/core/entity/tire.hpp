#pragma once
#include "box2d/box2d.h"
#include "core/entity/car_properties.hpp"
#include "core/physics/world.hpp"
#include "core/entity/entity.hpp"

class Tire : public Entity {
private:
    // vars
    float targetSpeed = 0.0;

public:
    bool steerable;

    Tire(
        World& world,
        int carEntityId,
        b2Vec2 position, 
        float angle=0.0f,
        float width=0.2f, 
        float height=0.2f,
        bool steerable=false,
        bool enablePreSolveEvents=false
    );
    ~Tire() { b2DestroyBody(bodyId); };

    void Update(float deltaTime, float driveInput, bool isBoosting, const CarProperties& props);
};