#pragma once
#include "box2d/box2d.h"
#include "raylib/raylib.h"
#include "core/physics/world.hpp"
#include "core/vfx/render_style.hpp"

class Ball {
private:
    World& world;

    b2BodyId bodyId;
    float radius;
    float pixelRadius;

public:
    Ball(
        World& world, 
        b2Vec2 position, 
        float radius, 
        float friction=0.3f, 
        float restitution=0.7f
    );
    ~Ball();
    
    // reset ball to a position
    void Reset(b2Vec2 position);

    // getters
    inline b2Vec2 Position() const { return b2Body_GetPosition(bodyId); }
    inline b2Vec2 Velocity() const { return b2Body_GetLinearVelocity(bodyId); }
    inline float Speed() const { return b2Length(b2Body_GetLinearVelocity(bodyId)); }
    inline b2Rot Rotation() const { return b2Body_GetRotation(bodyId); }
    inline float Angle() const { return b2Rot_GetAngle(this->Rotation()); }
    inline float Radius() const { return this->radius; }
    inline b2BodyId GetBodyId() const { return bodyId; }
    // drawing
    void Draw(const RenderStyle& style);
};