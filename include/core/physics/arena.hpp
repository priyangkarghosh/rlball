#pragma once
#include "box2d/box2d.h"
#include "raylib.h"
#include "core/physics/world.hpp"
#include <vector>

class Arena {
private:
    World* world;
    b2WorldId worldId;
    b2Vec2 position;
    b2Vec2 size;
    float cornerRadius;
    int bevelSegments;
    float goalWidth;
    float goalDepth;
    
    float wallThickness; 
    std::vector<b2BodyId> wallBodies;
    
    void CreateBoundaries();
    void CreateStraightWalls(float halfWidth, float halfHeight);
    void CreateRoundedWalls(float halfWidth, float halfHeight);
    void CreateGoalBox(b2Vec2 center, float width, float depth, float dir);
    void CreateWall(b2Vec2 pos, b2Vec2 halfSize, float angle);
    void CreateCornerArc(b2Vec2 center, float radius, float startAngle, float endAngle);
    
public:
    Arena(
        World* world,
        b2Vec2 position,
        b2Vec2 size,
        float cornerRadius = 0.0f,
        int bevelSegments = 8,
        float goalWidth = 0.0f,
        float goalDepth = 0.0f
    );
    ~Arena();
    
    void Draw(Color wallColour, Color bodyColour, bool debugDraw = false);
};