#pragma once
#include "raylib/raylib.h"
#include "box2d/box2d.h"
#include "core/physics/world.hpp"
#include "core/entity/render_style.hpp"
#include <algorithm>
#include <vector>
#include <cmath>

struct ArenaProperties {
    b2Vec2 position;
    b2Vec2 size;
    float cornerRadius = 0.0f;
    int bevelSegments = 8;
    float goalWidth = 0.0f;
    float goalDepth = 0.0f;
    float wallThickness = 0.2f;
};

class Arena {
private:
    const World& world;
    const ArenaProperties& props;
    std::vector<b2BodyId> wallBodies;
    
    void CreateBoundaries();
    void CreateStraightWalls(float halfWidth, float halfHeight, float cornerRadius);
    void CreateRoundedWalls(float halfWidth, float halfHeight, float cornerRadius);
    void CreateGoalBox(b2Vec2 center, float width, float depth, float dir);
    void CreateWall(b2Vec2 pos, b2Vec2 halfSize, float angle);
    void CreateCornerArc(b2Vec2 center, float radius, float startAngle, float endAngle);
    void DrawGoals(float centerX, float centerY, float halfWidth, float wallThickness, const RenderStyle& style);
    void DrawFieldMarkings(float centerX, float centerY, float halfWidth, float halfHeight, const RenderStyle& style);

public:
    Arena(const World& world, const ArenaProperties& props);
    ~Arena();
    void Draw(const RenderStyle& style);
};