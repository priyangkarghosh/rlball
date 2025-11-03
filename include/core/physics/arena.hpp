#pragma once
#include "raylib.h"
#include "box2d/box2d.h"
#include "core/physics/world.hpp"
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

struct ArenaStyle {
    Color fieldColor = {82, 112, 70, 255};
    Color wallColor = {30, 30, 35, 255};
    Color goalFrameColor = {20, 20, 25, 255};
    Color lineColor = {255, 255, 255, 200};
    Color accentColor = {255, 200, 0, 255};
    
    float lineThickness = 2.0f;
    float thickLineThickness = 3.5f;
    float centerSpotRadius = 5.0f;
    float centerCircleRadius = 1.5f; // meters
    float goalLineWidth = 8.0f;
    
    float goalBoxWidth = 2.5f;  // meters
    float goalBoxHeight = 4.5f; // meters
};

class Arena {
private:
    const World& world;
    const ArenaProperties& props;
    const ArenaStyle& style;
    std::vector<b2BodyId> wallBodies;
    
    void CreateBoundaries();
    void CreateStraightWalls(float halfWidth, float halfHeight, float cornerRadius);
    void CreateRoundedWalls(float halfWidth, float halfHeight, float cornerRadius);
    void CreateGoalBox(b2Vec2 center, float width, float depth, float dir);
    void CreateWall(b2Vec2 pos, b2Vec2 halfSize, float angle);
    void CreateCornerArc(b2Vec2 center, float radius, float startAngle, float endAngle);
    void DrawGoals(float centerX, float centerY, float halfWidth, float wallThickness);
    void DrawFieldMarkings(float centerX, float centerY, float halfWidth, float halfHeight);

public:
    Arena(const World& world, const ArenaProperties& props, const ArenaStyle& style);
    ~Arena();
    void Draw();
};