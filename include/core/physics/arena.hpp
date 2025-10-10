#pragma once
#include "box2d/box2d.h"
#include "raylib/raylib.h"
#include "core/physics/world.hpp"
#include <vector>

class Arena {
public:
    // constructor now takes a world pointer instead of worldId
    Arena(World* world, b2Vec2 position, b2Vec2 size, float cornerRadius = 0.5f, int bevelSegments = 8);
    ~Arena();
    
    // public interface
    void Draw(bool debugDraw = false);
    
    // getters
    b2Vec2 GetPosition() const { return position; }
    b2Vec2 GetSize() const { return size; }
    float GetCornerRadius() const { return cornerRadius; }
    int GetBevelSegments() const { return bevelSegments; }
    
private:
    // world reference
    World* world;
    b2WorldId worldId;
    
    // arena properties
    b2Vec2 position, size;
    float wallThickness; 

    float cornerRadius;
    int bevelSegments;
    
    // visual properties
    Color wallColor;
    Color debugColor;
    
    // physics bodies
    std::vector<b2BodyId> wallBodies;
    
    // internal methods
    void CreateBoundaries();
    void CreateWall(b2Vec2 pos, b2Vec2 halfSize, float angle);
    void CreateCornerArc(b2Vec2 center, float radius, float startAngle, float endAngle);
};