#include "core/physics/arena.hpp"
#include <cmath>
#include <algorithm>

Arena::Arena(
    World* world, 
    b2Vec2 position, 
    b2Vec2 size, 
    float cornerRadius, 
    int bevelSegments,
    float goalWidth,
    float goalDepth
) : world(world),
    worldId(world->GetWorldId()),
    position(position),
    size(size),
    cornerRadius(cornerRadius),
    bevelSegments(std::max(1, bevelSegments)),
    goalWidth(goalWidth),
    goalDepth(goalDepth),
    wallThickness(0.4f)
{
    CreateBoundaries();
}

Arena::~Arena() {
    for (b2BodyId body : wallBodies)
        if (b2Body_IsValid(body)) b2DestroyBody(body);
}

void Arena::CreateBoundaries() {
    float hw = size.x * 0.5f; float hh = size.y * 0.5f;
    cornerRadius = std::min(cornerRadius, std::min(hw, hh));
    if (cornerRadius <= 0.0f) CreateStraightWalls(hw, hh);
    else CreateRoundedWalls(hw, hh);
}

void Arena::CreateStraightWalls(float hw, float hh) {
    bool hasGoals = (goalWidth > 0 && goalDepth > 0);
    float hgw = goalWidth * 0.5f;
    
    // left wall
    // -> split it up if goals should be included
    if (hasGoals) {
        float gap = hh - hgw;
        CreateWall({position.x - hw + wallThickness/2, position.y - hh + gap/2}, {wallThickness/2, gap/2}, 0);
        CreateWall({position.x - hw + wallThickness/2, position.y + hh - gap/2}, {wallThickness/2, gap/2}, 0);
        CreateGoalBox({position.x - hw, position.y}, goalWidth, goalDepth, -1.0f);
    } else CreateWall({position.x - hw + wallThickness/2, position.y}, {wallThickness/2, hh}, 0);
    
    // right wall
    // -> split it up if goals should be included
    if (hasGoals) {
        float gap = hh - hgw;
        CreateWall({position.x + hw - wallThickness/2, position.y - hh + gap/2}, {wallThickness/2, gap/2}, 0);
        CreateWall({position.x + hw - wallThickness/2, position.y + hh - gap/2}, {wallThickness/2, gap/2}, 0);
        CreateGoalBox({position.x + hw, position.y}, goalWidth, goalDepth, 1.0f);
    } else CreateWall({position.x + hw - wallThickness/2, position.y}, {wallThickness/2, hh}, 0);
    
    // create the top and bottom walls
    CreateWall({position.x, position.y - hh + wallThickness/2}, {hw, wallThickness/2}, 0);
    CreateWall({position.x, position.y + hh - wallThickness/2}, {hw, wallThickness/2}, 0);
}

void Arena::CreateRoundedWalls(float hw, float hh) {
    // whether there should be goals extruded from the arena
    bool extrudeGoals = (goalWidth > 0 && goalDepth > 0);

    // variables
    float ew = hw - cornerRadius; // adjusted width
    float eh = hh - cornerRadius; // adjusted height
    float hgw = goalWidth * 0.5f;

    // left wall
    // -> split it up if goals should be included
    if (extrudeGoals) {
        float gap = eh - hgw;
        CreateWall({position.x - hw + wallThickness/2, position.y - eh + gap/2}, {wallThickness/2, gap/2}, 0);
        CreateWall({position.x - hw + wallThickness/2, position.y + eh - gap/2}, {wallThickness/2, gap/2}, 0);
        CreateGoalBox({position.x - hw, position.y}, goalWidth, goalDepth, -1.0f);
    } else CreateWall({position.x - hw + wallThickness/2, position.y}, {wallThickness/2, eh}, 0);
    
    // right wall
    // -> split it up if goals should be included
    if (extrudeGoals) {
        float gap = eh - hgw;
        CreateWall({position.x + hw - wallThickness/2, position.y - eh + gap/2}, {wallThickness/2, gap/2}, 0);
        CreateWall({position.x + hw - wallThickness/2, position.y + eh - gap/2}, {wallThickness/2, gap/2}, 0);
        CreateGoalBox({position.x + hw, position.y}, goalWidth, goalDepth, 1.0f);
    } else CreateWall({position.x + hw - wallThickness/2, position.y}, {wallThickness/2, eh}, 0);
    
    // create the top and bottom walls
    CreateWall({position.x, position.y - hh + wallThickness/2}, {ew, wallThickness/2}, 0);
    CreateWall({position.x, position.y + hh - wallThickness/2}, {ew, wallThickness/2}, 0);
    
    // create the rounded corners
    CreateCornerArc({position.x - hw + cornerRadius, position.y - hh + cornerRadius}, cornerRadius, B2_PI, B2_PI * 1.5f);
    CreateCornerArc({position.x + hw - cornerRadius, position.y - hh + cornerRadius}, cornerRadius, B2_PI * 1.5f, B2_PI * 2.0f);
    CreateCornerArc({position.x + hw - cornerRadius, position.y + hh - cornerRadius}, cornerRadius, 0, B2_PI * 0.5f);
    CreateCornerArc({position.x - hw + cornerRadius, position.y + hh - cornerRadius}, cornerRadius, B2_PI * 0.5f, B2_PI);
}

void Arena::CreateGoalBox(b2Vec2 center, float width, float depth, float dir) {
    float hw = width * 0.5f;    
    CreateWall({center.x + dir * depth/2, center.y - hw - wallThickness/2}, {depth/2, wallThickness/2}, 0);
    CreateWall({center.x + dir * (depth - wallThickness/2), center.y}, {wallThickness/2, hw}, 0);
    CreateWall({center.x + dir * depth/2, center.y + hw + wallThickness/2}, {depth/2, wallThickness/2}, 0);
}

void Arena::CreateWall(b2Vec2 pos, b2Vec2 halfSize, float angle) {
    b2BodyDef def = b2DefaultBodyDef();
    def.type = b2_staticBody;
    def.position = pos;
    def.rotation = b2MakeRot(angle);
    
    b2BodyId body = b2CreateBody(worldId, &def);
    wallBodies.push_back(body);
    
    b2ShapeDef shapeDef = b2DefaultShapeDef();
    shapeDef.material.friction = 0.3f;
    shapeDef.material.restitution = 0.5f;
    
    b2Polygon box = b2MakeBox(halfSize.x, halfSize.y);
    b2CreatePolygonShape(body, &shapeDef, &box);
}

void Arena::CreateCornerArc(b2Vec2 center, float radius, float startAngle, float endAngle) {
    float angleStep = (endAngle - startAngle) / bevelSegments;
    float midRadius = radius - wallThickness / 2.0f;
    
    for (int i = 0; i < bevelSegments; ++i) {
        float midAngle = startAngle + angleStep * (i + 0.5f);
        b2Vec2 segmentCenter = {
            center.x + cosf(midAngle) * midRadius,
            center.y + sinf(midAngle) * midRadius
        };
        
        float segmentLength = 2.0f * midRadius * sinf(angleStep * 0.5f);
        float segmentAngle = midAngle + B2_PI * 0.5f;
        
        CreateWall(segmentCenter, {segmentLength / 2.0f, wallThickness / 2.0f}, segmentAngle);
    }
}

void Arena::Draw(Color wallColour, Color outlineColour, bool debugDraw) {
    float hwp = world->MetersToPixels(size.x * 0.5f);
    float hhp = world->MetersToPixels(size.y * 0.5f);
    float xp = world->MetersToPixels(position.x);
    float yp = world->MetersToPixels(position.y);
    float crp = world->MetersToPixels(cornerRadius);
    float wtp = world->MetersToPixels(wallThickness);
    
    // draw goal backgrounds if goals exist
    // if (goalWidth > 0 && goalDepth > 0) {
    //     float hgw = world->MetersToPixels(goalWidth * 0.5f);
    //     float gdp = world->MetersToPixels(goalDepth);

    //     // left goal (red)
    //     DrawRectangle(
    //         xp - hwp - gdp,          // x
    //         yp - hgw,                // y
    //         gdp,                     // width
    //         hgw * 2,                 // height
    //         RED                      // color
    //     );

    //     // right goal (blue)
    //     DrawRectangle(
    //         xp + hwp,                // x
    //         yp - hgw,                // y
    //         gdp,                     // width
    //         hgw * 2,                 // height
    //         BLUE                     // color
    //     );
    // }

    // draw outer arena
    float minDim = std::min(hwp * 2, hhp * 2);
    float normRadius = std::clamp((crp * 2) / minDim, 0.0f, 1.0f);
    Rectangle outer = {xp - hwp, yp - hhp, hwp * 2, hhp * 2};
    int segments = std::clamp(bevelSegments * 4, 4, 32);
    DrawRectangleRounded(outer, normRadius, segments, wallColour);

    // debug visualization...
    if (debugDraw) {
        for (b2BodyId body : wallBodies) {
            if (!b2Body_IsValid(body)) continue;
            
            b2Transform transform = b2Body_GetTransform(body);
            int shapeCount = b2Body_GetShapeCount(body);
            b2ShapeId shapes[shapeCount];
            b2Body_GetShapes(body, shapes, shapeCount);
            
            for (int i = 0; i < shapeCount; ++i) {
                if (b2Shape_GetType(shapes[i]) != b2_polygonShape) continue;
                
                b2Polygon poly = b2Shape_GetPolygon(shapes[i]);
                for (int j = 0; j < poly.count; ++j) {
                    b2Vec2 v1 = world->MetersToPixels(b2TransformPoint(transform, poly.vertices[j]));
                    b2Vec2 v2 = world->MetersToPixels(b2TransformPoint(transform, poly.vertices[(j + 1) % poly.count]));
                    DrawLineEx({v1.x, v1.y}, {v2.x, v2.y}, 2.0f, outlineColour);
                }
            }
        }
    }
}
