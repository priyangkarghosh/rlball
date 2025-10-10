#include "core/physics/arena.hpp"
#include <cmath>
#include <assert.h>

Arena::Arena(
    World* world, 
    b2Vec2 position, 
    b2Vec2 size, 
    float cornerRadius, 
    int bevelSegments
) : world(world),
    worldId(world->GetWorldId()),
    position(position),
    size(size),
    cornerRadius(cornerRadius),
    bevelSegments(bevelSegments),
    wallThickness(0.4f),
    wallColor(GRAY),
    debugColor(GREEN) 
{
    // ensure we have at least 1 segment per corner
    if (bevelSegments < 1) bevelSegments = 1;
    CreateBoundaries();
}

Arena::~Arena() {
    // destroy all wall bodies
    for (b2BodyId body : wallBodies) {
        if (b2Body_IsValid(body)) {
            b2DestroyBody(body);
        }
    }
    wallBodies.clear();
}

void Arena::CreateBoundaries() {
    // calculate inner bounds
    float halfWidth = size.x * 0.5f;
    float halfHeight = size.y * 0.5f;
    
    // make sure corners aren't too big
    // -> the roundest an arena can be is a circle
    float maxRadius = fminf(halfWidth, halfHeight);
    if (cornerRadius > maxRadius) cornerRadius = maxRadius;
    
    // if the corner radius is 0, then just make it a box
    if (cornerRadius <= 0.0f) {
        // top wall
        b2Vec2 topPos = {position.x, position.y - halfHeight + wallThickness/2};
        CreateWall(topPos, {halfWidth, wallThickness/2}, 0);
        
        // bottom wall
        b2Vec2 bottomPos = {position.x, position.y + halfHeight - wallThickness/2};
        CreateWall(bottomPos, {halfWidth, wallThickness/2}, 0);
        
        // left wall
        b2Vec2 leftPos = {position.x - halfWidth + wallThickness/2, position.y};
        CreateWall(leftPos, {wallThickness/2, halfHeight}, 0);
        
        // right wall
        b2Vec2 rightPos = {position.x + halfWidth - wallThickness/2, position.y};
        CreateWall(rightPos, {wallThickness/2, halfHeight}, 0);  
        return;
    }
    
    // calculate sizes for edge walls
    // -> they have to be shortened cause of the corners
    float edgeWidth = halfWidth - cornerRadius;
    assert(edgeWidth > 0);

    float edgeHeight = halfHeight - cornerRadius;
    assert(edgeHeight > 0);

    // top wall
    b2Vec2 topPos = {position.x, position.y - halfHeight + wallThickness/2};
    CreateWall(topPos, {edgeWidth, wallThickness/2}, 0);
    
    // bottom wall
    b2Vec2 bottomPos = {position.x, position.y + halfHeight - wallThickness/2};
    CreateWall(bottomPos, {edgeWidth, wallThickness/2}, 0);
    
    // left wall
    b2Vec2 leftPos = {position.x - halfWidth + wallThickness/2, position.y};
    CreateWall(leftPos, {wallThickness/2, edgeHeight}, 0);
    
    // right wall
    b2Vec2 rightPos = {position.x + halfWidth - wallThickness/2, position.y};
    CreateWall(rightPos, {wallThickness/2, edgeHeight}, 0);
    
    // top-left corner 
    CreateCornerArc({
        position.x - halfWidth + cornerRadius,
        position.y - halfHeight + cornerRadius
    }, cornerRadius, B2_PI, B2_PI * 1.5f
    );
    
    // top-right corner
    CreateCornerArc({
        position.x + halfWidth - cornerRadius,
        position.y - halfHeight + cornerRadius
    }, cornerRadius, B2_PI * 1.5f, B2_PI * 2.0f);
    
    // bottom-right corner
    CreateCornerArc({
        position.x + halfWidth - cornerRadius,
        position.y + halfHeight - cornerRadius
    }, cornerRadius, 0, B2_PI * 0.5f);
    
    // bottom-left corner
    CreateCornerArc({
        position.x - halfWidth + cornerRadius,
        position.y + halfHeight - cornerRadius
    }, cornerRadius, B2_PI * 0.5f, B2_PI);
}

void Arena::CreateWall(b2Vec2 pos, b2Vec2 halfSize, float angle) {
    b2BodyDef wallDef = b2DefaultBodyDef();
    wallDef.type = b2_staticBody;
    wallDef.position = pos;
    wallDef.rotation = b2MakeRot(angle);
    
    b2BodyId wallBody = b2CreateBody(worldId, &wallDef);
    wallBodies.push_back(wallBody);
    
    b2Polygon box = b2MakeBox(halfSize.x, halfSize.y);
    
    b2ShapeDef shapeDef = b2DefaultShapeDef();
    shapeDef.material.friction = 0.3f;
    shapeDef.material.restitution = 0.5f;
    
    b2CreatePolygonShape(wallBody, &shapeDef, &box);
}

void Arena::CreateCornerArc(b2Vec2 center, float radius, float startAngle, float endAngle) {
    // calculate the step size per segment
    float angleStep = (endAngle - startAngle) / bevelSegments;
    
    // calculate the radius at the middle of the wall
    float midRadius = radius - wallThickness / 2.0f;
    for (int i = 0; i < bevelSegments; ++i) {
        float a1 = startAngle + angleStep * i;
        float a2 = a1 + angleStep;
        
        // calculate the midpoint angle for this segment
        // -> use this to calculate segment center
        float midAngle = (a1 + a2) * 0.5f;
        b2Vec2 segmentCenter = {
            center.x + cosf(midAngle) * midRadius,
            center.y + sinf(midAngle) * midRadius
        };
        
        // calculate the segment length
        float chordAngle = angleStep;
        float segmentLength = 2.0f * midRadius * sinf(chordAngle * 0.5f);
        float segmentAngle = midAngle + B2_PI * 0.5f;
        
        // create the wall segment
        CreateWall(
            segmentCenter, 
            {segmentLength / 2.0f, wallThickness / 2.0f}, 
            segmentAngle
        );
    }
}

void Arena::Draw(bool debugDraw) {
    // convert meters to pixels for drawing using World's conversion methods
    float halfWidthPixels = world->MetersToPixels(size.x / 2.0f);
    float halfHeightPixels = world->MetersToPixels(size.y / 2.0f);
    float posXPixels = world->MetersToPixels(position.x);
    float posYPixels = world->MetersToPixels(position.y);
    float cornerRadiusPixels = world->MetersToPixels(cornerRadius);
    float wallThicknessPixels = world->MetersToPixels(wallThickness);
    
    // calculate the normalized corner radius (0 to 1)
    float minDim = fminf(halfWidthPixels * 2, halfHeightPixels * 2);
    float normalizedRadius = (cornerRadiusPixels * 2) / minDim;
    
    // clamp to valid range [0, 1]
    if (normalizedRadius > 1.0f) normalizedRadius = 1.0f;
    if (normalizedRadius < 0.0f) normalizedRadius = 0.0f;
    
    // draw the arena walls as a rounded rectangle
    Rectangle outerRect = {
        posXPixels - halfWidthPixels,
        posYPixels - halfHeightPixels,
        halfWidthPixels * 2,
        halfHeightPixels * 2
    };
    
    // draw outer rounded rectangle
    int drawSegments = bevelSegments * 4; // total segments for all 4 corners
    if (drawSegments < 4) drawSegments = 4;
    if (drawSegments > 32) drawSegments = 32; // clamp for performance
    
    DrawRectangleRounded(outerRect, normalizedRadius, drawSegments, wallColor);
    
    // draw inner area
    Rectangle innerRect = {
        posXPixels - halfWidthPixels + wallThicknessPixels,
        posYPixels - halfHeightPixels + wallThicknessPixels,
        (halfWidthPixels * 2) - wallThicknessPixels * 2,
        (halfHeightPixels * 2) - wallThicknessPixels * 2
    };
    
    // calculate inner corner radius
    float innerCornerRadiusPixels = fmaxf(0, cornerRadiusPixels - wallThicknessPixels);
    float innerMinDim = fminf(innerRect.width, innerRect.height);
    float innerNormalizedRadius = innerMinDim > 0 ? (innerCornerRadiusPixels * 2) / innerMinDim : 0;
    
    // clamp inner radius
    if (innerNormalizedRadius > 1.0f) innerNormalizedRadius = 1.0f;
    if (innerNormalizedRadius < 0.0f) innerNormalizedRadius = 0.0f;
    
    // draw inner rounded rectangle
    DrawRectangleRounded(innerRect, innerNormalizedRadius, drawSegments, DARKGRAY);
    
    if (debugDraw) {
        for (b2BodyId body : wallBodies) {
            if (!b2Body_IsValid(body)) continue;
            
            b2Transform transform = b2Body_GetTransform(body);
            int shapeCount = b2Body_GetShapeCount(body);
            
            if (shapeCount > 0) {
                b2ShapeId* shapes = new b2ShapeId[shapeCount];
                b2Body_GetShapes(body, shapes, shapeCount);
                
                for (int i = 0; i < shapeCount; ++i) {
                    b2ShapeType shapeType = b2Shape_GetType(shapes[i]);
                    
                    if (shapeType == b2_polygonShape) {
                        b2Polygon polygon = b2Shape_GetPolygon(shapes[i]);
                        
                        // Transform and draw the polygon outline
                        for (int j = 0; j < polygon.count; ++j) {
                            int nextJ = (j + 1) % polygon.count;
                            
                            b2Vec2 v1 = world->MetersToPixels(b2TransformPoint(transform, polygon.vertices[j]));
                            b2Vec2 v2 = world->MetersToPixels(b2TransformPoint(transform, polygon.vertices[nextJ]));
                            
                            DrawLineEx(
                                {v1.x, v1.y}, {v2.x, v2.y}, 2.0f, debugColor
                            );
                        }
                    }
                }
                
                delete[] shapes;
            }
        }
    }
}