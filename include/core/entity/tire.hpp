#pragma once
#include "box2d/box2d.h"
#include "core/entity/car_properties.hpp"
#include "core/physics/world.hpp"

class Tire {
private:
    // physics bodies
    const World& world;

    // vars
    float targetSpeed = 0.0;

public:
    b2BodyId bodyId;
    bool steerable;

    Tire(
        World& world,
        b2Vec2 position, 
        float angle=0.0f,
        float width=0.2f, 
        float height=0.2f,
        bool steerable=false
    );
    ~Tire() { b2DestroyBody(bodyId); };

    void Update(float deltaTime, float driveInput, bool isBoosting, const CarProperties& props);
    
    inline b2Vec2 Position() const { return b2Body_GetPosition(bodyId); }
    inline b2Vec2 Velocity() const { return b2Body_GetLinearVelocity(bodyId); }
    inline float Speed() const { return b2Length(b2Body_GetLinearVelocity(bodyId)); }
    inline b2Rot Rotation() const { return b2Body_GetRotation(bodyId); }
    inline float Angle() const { return b2Rot_GetAngle(this->Rotation()); }
};