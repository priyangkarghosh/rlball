#include "core/physics/arena.hpp"

Arena::Arena(
    const World& world, 
    const ArenaProperties& props
) : world(world),
    props(props)
{
    CreateBoundaries();
}

Arena::~Arena() {
    for (b2BodyId body : wallBodies)
        if (b2Body_IsValid(body)) b2DestroyBody(body);
}

void Arena::CreateBoundaries() {
    float hw = props.size.x * 0.5f;
    float hh = props.size.y * 0.5f;
    float cornerRadius = std::min(props.cornerRadius, std::min(hw, hh));
    
    if (cornerRadius <= 0.0f) CreateStraightWalls(hw, hh, cornerRadius);
    else CreateRoundedWalls(hw, hh, cornerRadius);
}

void Arena::CreateStraightWalls(float hw, float hh, float cornerRadius) {
    float hgw = props.goalWidth * 0.5f;
    
    // check if there are goals
    if (props.goalWidth > 0 && props.goalDepth > 0) {
        float gap = hh - hgw;

        // left split
        CreateWall({props.position.x - hw + props.wallThickness/2, props.position.y - hh + gap/2}, {props.wallThickness/2, gap/2}, 0);
        CreateWall({props.position.x - hw + props.wallThickness/2, props.position.y + hh - gap/2}, {props.wallThickness/2, gap/2}, 0);
        CreateGoalBox({props.position.x - hw, props.position.y}, props.goalWidth, props.goalDepth, -1.0f);

        // right split
        CreateWall({props.position.x + hw - props.wallThickness/2, props.position.y - hh + gap/2}, {props.wallThickness/2, gap/2}, 0);
        CreateWall({props.position.x + hw - props.wallThickness/2, props.position.y + hh - gap/2}, {props.wallThickness/2, gap/2}, 0);
        CreateGoalBox({props.position.x + hw, props.position.y}, props.goalWidth, props.goalDepth, 1.0f);
    } else {
        CreateWall({props.position.x - hw + props.wallThickness/2, props.position.y}, {props.wallThickness/2, hh}, 0);
        CreateWall({props.position.x + hw - props.wallThickness/2, props.position.y}, {props.wallThickness/2, hh}, 0);
    }
    
    // top and bottom walls
    CreateWall({props.position.x, props.position.y - hh + props.wallThickness/2}, {hw, props.wallThickness/2}, 0);
    CreateWall({props.position.x, props.position.y + hh - props.wallThickness/2}, {hw, props.wallThickness/2}, 0);
}

void Arena::CreateRoundedWalls(float hw, float hh, float cornerRadius) {    
    float ew = hw - cornerRadius;
    float eh = hh - cornerRadius;
    float hgw = props.goalWidth * 0.5f;

    // check if we should add goal boxes
    if (props.goalWidth > 0 && props.goalDepth > 0) {
        float gap = eh - hgw;

        // left wall
        CreateWall({props.position.x - hw + props.wallThickness/2, props.position.y - eh + gap/2}, {props.wallThickness/2, gap/2}, 0);
        CreateWall({props.position.x - hw + props.wallThickness/2, props.position.y + eh - gap/2}, {props.wallThickness/2, gap/2}, 0);
        CreateGoalBox({props.position.x - hw, props.position.y}, props.goalWidth, props.goalDepth, -1.0f);

        // right wall
        CreateWall({props.position.x + hw - props.wallThickness/2, props.position.y - eh + gap/2}, {props.wallThickness/2, gap/2}, 0);
        CreateWall({props.position.x + hw - props.wallThickness/2, props.position.y + eh - gap/2}, {props.wallThickness/2, gap/2}, 0);
        CreateGoalBox({props.position.x + hw, props.position.y}, props.goalWidth, props.goalDepth, 1.0f);
    } 
    
    // otherwise
    else {
        CreateWall({props.position.x - hw + props.wallThickness/2, props.position.y}, {props.wallThickness/2, eh}, 0);
        CreateWall({props.position.x + hw - props.wallThickness/2, props.position.y}, {props.wallThickness/2, eh}, 0);
    }
    
    // top and bottom walls
    CreateWall({props.position.x, props.position.y - hh + props.wallThickness/2}, {ew, props.wallThickness/2}, 0);
    CreateWall({props.position.x, props.position.y + hh - props.wallThickness/2}, {ew, props.wallThickness/2}, 0);
    
    // rounded corners
    CreateCornerArc({props.position.x - hw + cornerRadius, props.position.y - hh + cornerRadius}, cornerRadius, B2_PI, B2_PI * 1.5f);
    CreateCornerArc({props.position.x + hw - cornerRadius, props.position.y - hh + cornerRadius}, cornerRadius, B2_PI * 1.5f, B2_PI * 2.0f);
    CreateCornerArc({props.position.x + hw - cornerRadius, props.position.y + hh - cornerRadius}, cornerRadius, 0, B2_PI * 0.5f);
    CreateCornerArc({props.position.x - hw + cornerRadius, props.position.y + hh - cornerRadius}, cornerRadius, B2_PI * 0.5f, B2_PI);
}

void Arena::CreateGoalBox(b2Vec2 center, float width, float depth, float dir) {
    float hw = width * 0.5f;
    CreateWall({center.x + dir * depth/2, center.y - hw - props.wallThickness/2}, {depth/2, props.wallThickness/2}, 0);
    CreateWall({center.x + dir * (depth - props.wallThickness/2), center.y}, {props.wallThickness/2, hw}, 0);
    CreateWall({center.x + dir * depth/2, center.y + hw + props.wallThickness/2}, {depth/2, props.wallThickness/2}, 0);
}

void Arena::CreateWall(b2Vec2 pos, b2Vec2 halfSize, float angle) {
    b2BodyDef def = b2DefaultBodyDef();
    def.type = b2_staticBody;
    def.position = pos;
    def.rotation = b2MakeRot(angle);
    
    b2BodyId body = b2CreateBody(world.GetWorldId(), &def);
    wallBodies.push_back(body);
    
    b2ShapeDef shapeDef = b2DefaultShapeDef();
    shapeDef.material.friction = 0.3f;
    shapeDef.material.restitution = 0.5f;
    
    b2Polygon box = b2MakeBox(halfSize.x, halfSize.y);
    b2CreatePolygonShape(body, &shapeDef, &box);
}

void Arena::CreateCornerArc(b2Vec2 center, float radius, float startAngle, float endAngle) {
    float angleStep = (endAngle - startAngle) / props.bevelSegments;
    float midRadius = radius - props.wallThickness / 2.0f;
    
    for (int i = 0; i < props.bevelSegments; ++i) {
        float midAngle = startAngle + angleStep * (i + 0.5f);
        b2Vec2 segmentCenter = {
            center.x + cosf(midAngle) * midRadius,
            center.y + sinf(midAngle) * midRadius
        };
        
        float segmentLength = 2.0f * midRadius * sinf(angleStep * 0.5f);
        float segmentAngle = midAngle + B2_PI * 0.5f;
        CreateWall(segmentCenter, {segmentLength / 2.0f, props.wallThickness / 2.0f}, segmentAngle);
    }
}

void Arena::Draw(const RenderStyle& style) {
    // convert measurements to pixel space
    const float halfWidthPixels = world.MetersToPixels(props.size.x * 0.5f);
    const float halfHeightPixels = world.MetersToPixels(props.size.y * 0.5f);
    const float centerXPixels = world.MetersToPixels(props.position.x);
    const float centerYPixels = world.MetersToPixels(props.position.y);
    const float cornerRadiusPixels = world.MetersToPixels(props.cornerRadius);
    const float wallThicknessPixels = world.MetersToPixels(props.wallThickness);
    
    const int segments = std::clamp(props.bevelSegments * 4, 4, 32);
    
    // arena walls
    const Rectangle outerRect = {
        centerXPixels - halfWidthPixels, 
        centerYPixels - halfHeightPixels, 
        halfWidthPixels * 2, 
        halfHeightPixels * 2
    };
    
    // playing field
    const Rectangle fieldRect = {
        centerXPixels - halfWidthPixels + wallThicknessPixels, 
        centerYPixels - halfHeightPixels + wallThicknessPixels, 
        (halfWidthPixels * 2) - 2 * wallThicknessPixels, 
        (halfHeightPixels * 2) - 2 * wallThicknessPixels
    };
    
    // corner radii
    const float outerMinDim = std::min(outerRect.width, outerRect.height);
    const float outerNormalizedRadius = std::clamp(
        cornerRadiusPixels / (outerMinDim * 0.5f),
        0.0f, 1.0f
    );
    
    const float innerMinDim = std::min(fieldRect.width, fieldRect.height);
    const float innerCornerRadius = std::max(0.0f, cornerRadiusPixels - wallThicknessPixels);
    const float innerNormalizedRadius = std::clamp(
        innerCornerRadius / (innerMinDim * 0.5f), 
        0.0f, 1.0f
    );
    
    // draw arena
    DrawRectangleRounded(outerRect, outerNormalizedRadius, segments, style.wallColour);
    DrawRectangleRounded(fieldRect, innerNormalizedRadius, segments, style.fieldColour);

    DrawFieldMarkings(centerXPixels, centerYPixels, halfWidthPixels, halfHeightPixels, style);
    if (props.goalWidth > 0 && props.goalDepth > 0)
        DrawGoals(centerXPixels, centerYPixels, halfWidthPixels, wallThicknessPixels, style);
}

void Arena::DrawGoals(
    float centerX,
    float centerY,
    float halfWidth,
    float wallThickness,
    const RenderStyle& style
) {
    const float goalWidthPixels = world.MetersToPixels(props.goalWidth);
    const float goalDepthPixels = world.MetersToPixels(props.goalDepth);
    const float halfGoalWidth = goalWidthPixels * 0.5f;
    
    // left goal (Team A)
    const Rectangle leftOuter = {
        centerX - halfWidth - goalDepthPixels,
        centerY - halfGoalWidth - wallThickness,
        goalDepthPixels + wallThickness,
        goalWidthPixels + 2 * wallThickness
    };
    DrawRectangleRec(leftOuter, style.goalFrameColour);
    
    const Rectangle leftInner = {
        centerX - halfWidth - goalDepthPixels + wallThickness,
        centerY - halfGoalWidth,
        goalDepthPixels,
        goalWidthPixels
    };
    DrawRectangleRec(leftInner, Fade(style.teamA, style.goalInteriorAlpha));
    
    // left goal line
    DrawRectangleRec({
        centerX - halfWidth - style.goalLineWidth + wallThickness,
        centerY - halfGoalWidth,
        style.goalLineWidth,
        goalWidthPixels
    }, style.accentColour);
    
    // right goal (Team B)
    const Rectangle rightOuter = {
        centerX + halfWidth,
        centerY - halfGoalWidth - wallThickness,
        goalDepthPixels,
        goalWidthPixels + 2 * wallThickness
    };
    DrawRectangleRec(rightOuter, style.goalFrameColour);
    
    const Rectangle rightInner = {
        centerX + halfWidth - wallThickness,
        centerY - halfGoalWidth,
        goalDepthPixels,
        goalWidthPixels
    };
    DrawRectangleRec(rightInner, Fade(style.teamB, style.goalInteriorAlpha));
    
    // right goal line
    DrawRectangleRec({
        centerX + halfWidth - wallThickness,
        centerY - halfGoalWidth,
        style.goalLineWidth,
        goalWidthPixels
    }, style.accentColour);
}

void Arena::DrawFieldMarkings(
    float centerX,
    float centerY,
    float halfWidth,
    float halfHeight,
    const RenderStyle& style
) {
    const float wallThicknessPixels = world.MetersToPixels(props.wallThickness);
    const float fieldLeft = centerX - halfWidth + wallThicknessPixels;
    const float fieldRight = centerX + halfWidth - wallThicknessPixels;
    const float fieldTop = centerY - halfHeight + wallThicknessPixels;
    const float fieldBottom = centerY + halfHeight - wallThicknessPixels;
    
    // center line
    DrawLineEx(
        {centerX, fieldTop},
        {centerX, fieldBottom},
        style.thickLineThickness,
        style.lineColour
    );
    
    // center circle
    const float centerRadiusPixels = world.MetersToPixels(style.centerCircleRadius);
    DrawRing(
        {centerX, centerY},
        centerRadiusPixels - 1.0f,
        centerRadiusPixels + 1.0f,
        0, 360, 64,
        style.lineColour
    );
    
    // center spot
    DrawCircleV({centerX, centerY}, style.centerSpotRadius, style.accentColour);
    
    // goal boxes
    const float boxWidthPixels = world.MetersToPixels(style.goalBoxWidth);
    const float boxHeightPixels = world.MetersToPixels(style.goalBoxHeight);
    const float halfBoxHeight = boxHeightPixels * 0.5f;
    
    // left goal box
    DrawRectangleLinesEx(
        {fieldLeft, centerY - halfBoxHeight, boxWidthPixels, boxHeightPixels},
        style.lineThickness,
        style.lineColour
    );
    
    // right goal box
    DrawRectangleLinesEx(
        {fieldRight - boxWidthPixels, centerY - halfBoxHeight, boxWidthPixels, boxHeightPixels},
        style.lineThickness,
        style.lineColour
    );
}