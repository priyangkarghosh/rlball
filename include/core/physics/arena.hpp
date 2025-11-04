#pragma once
#include "raylib/raylib.h"
#include "box2d/box2d.h"
#include "core/physics/world.hpp"
#include "core/vfx/render_style.hpp"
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

    enum class Side { Left = -1, Right = 1 };
    struct Layout {
        float hw, hh;           // half width/height
        float ew, eh;           // effective width/height
        float hgw;              // half goal width
        float cornerRadius;
        b2Vec2 center;
    };
    Layout ComputeLayout() const;
    
    // wall creation
    void CreateBoundaries();
    void CreateSideWalls(const Layout& layout, bool hasGoals);
    void CreateTopBottomWalls(const Layout& layout, bool rounded);
    void CreateGoalBox(b2Vec2 center, Side side);
    void CreateWall(b2Vec2 pos, b2Vec2 halfSize, float angle);
    void CreateCornerArc(b2Vec2 center, float radius, float startAngle, float endAngle);
    void CreateCorners(const Layout& layout);
    
    // cached rendering data
    struct RenderCache {
        Rectangle outerRect;
        Rectangle fieldRect;
        float outerRadius;
        float innerRadius;
        int segments;
        
        struct GoalGeometry {
            Rectangle outer;
            Rectangle inner;
            Rectangle goalLine;
            Vector2 textPos;
        };
        GoalGeometry leftGoal;
        GoalGeometry rightGoal;
        
        struct FieldBounds {
            float left, right, top, bottom;
        } field;
        
        float centerRadius;
        float goalBoxWidth;
        float goalBoxDepth;
    };
    mutable RenderCache renderCache;
    mutable bool cacheValid = false;
    
    // internal rendering related methods
    void UpdateRenderCache(const RenderStyle& style) const;
    void DrawGoal(const RenderCache::GoalGeometry& goal, Color teamColor, const RenderStyle& style, int score) const;
    void DrawFieldMarkings(const RenderCache& cache, const RenderStyle& style) const;
    
public:
    Arena(const World& world, const ArenaProperties& props);
    ~Arena();
    void Draw(const RenderStyle& style, int scoreA, int scoreB);
    void InvalidateRenderCache() { cacheValid = false; }
};