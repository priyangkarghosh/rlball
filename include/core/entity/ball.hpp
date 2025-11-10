#pragma once
#include "box2d/box2d.h"
#include "raylib/raylib.h"
#include "core/physics/world.hpp"
#include "core/vfx/render_style.hpp"
#include "core/entity/entity.hpp"

class Ball : public Entity {
private:
    float radius;
    float pixelRadius;

public:
    Ball(
        World& world, 
        b2Vec2 position, 
        float radius, 
        float friction=0.3f, 
        float restitution=0.7f,
        bool enablePreSolveEvents=false
    );
    ~Ball();
    
    // getters
    inline float Radius() const { return this->radius; }

    // drawing
    void Draw(const RenderStyle& style);
};