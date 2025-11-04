#include "core/physics/arena.hpp"

Arena::Arena(
    const World& world, 
    const ArenaProperties& props
) : world(world), 
    props(props) { CreateBoundaries(); }

Arena::~Arena() {
    for (b2BodyId body : wallBodies)
        if (b2Body_IsValid(body)) b2DestroyBody(body);
}

Arena::Layout Arena::ComputeLayout() const {
    Layout layout;
    layout.hw = props.size.x * 0.5f;
    layout.hh = props.size.y * 0.5f;
    layout.cornerRadius = std::min(props.cornerRadius, std::min(layout.hw, layout.hh));
    layout.ew = layout.hw - layout.cornerRadius;
    layout.eh = layout.hh - layout.cornerRadius;
    layout.hgw = props.goalWidth * 0.5f;
    layout.center = props.position;
    return layout;
}

void Arena::CreateBoundaries() {
    Layout layout = ComputeLayout();
    bool hasGoals = props.goalWidth > 0 && props.goalDepth > 0;
    bool rounded = layout.cornerRadius > 0.0f;
    
    CreateSideWalls(layout, hasGoals);
    CreateTopBottomWalls(layout, rounded);
    if (rounded) CreateCorners(layout);
}

void Arena::CreateSideWalls(const Layout& layout, bool hasGoals) {
    auto createSide = [&](Side side) {
        float x = layout.center.x + static_cast<float>(side) * (layout.hw - props.wallThickness / 2);
        float effectiveHeight = layout.cornerRadius > 0 ? layout.eh : layout.hh;
        
        if (hasGoals) {
            float gap = effectiveHeight - layout.hgw;
            CreateWall({x, layout.center.y - effectiveHeight + gap / 2}, {props.wallThickness / 2, gap / 2}, 0);
            CreateWall({x, layout.center.y + effectiveHeight - gap / 2}, {props.wallThickness / 2, gap / 2}, 0);
            CreateGoalBox({layout.center.x + static_cast<float>(side) * layout.hw, layout.center.y}, side);
        } else CreateWall({x, layout.center.y}, {props.wallThickness / 2, effectiveHeight}, 0);
    };
    
    createSide(Side::Left);
    createSide(Side::Right);
}

void Arena::CreateTopBottomWalls(const Layout& layout, bool rounded) {
    float effectiveWidth = rounded ? layout.ew : layout.hw;
    float offsetY = layout.hh - props.wallThickness / 2;
    
    CreateWall({layout.center.x, layout.center.y - offsetY}, {effectiveWidth, props.wallThickness / 2}, 0);
    CreateWall({layout.center.x, layout.center.y + offsetY}, {effectiveWidth, props.wallThickness / 2}, 0);
}

void Arena::CreateGoalBox(b2Vec2 center, Side side) {
    float dir = static_cast<float>(side);
    float hw = props.goalWidth * 0.5f;
    float d = props.goalDepth;
    float t = props.wallThickness;
    
    CreateWall({center.x + dir * d / 2, center.y - hw - t / 2}, {d / 2, t / 2}, 0);
    CreateWall({center.x + dir * (d - t / 2), center.y}, {t / 2, hw}, 0);
    CreateWall({center.x + dir * d / 2, center.y + hw + t / 2}, {d / 2, t / 2}, 0);
}

void Arena::CreateCorners(const Layout& layout) {
    struct Corner { b2Vec2 offset; float startAngle; float endAngle; };
    const Corner corners[] = {
        {{-layout.hw + layout.cornerRadius, -layout.hh + layout.cornerRadius}, B2_PI, B2_PI * 1.5f},
        {{ layout.hw - layout.cornerRadius, -layout.hh + layout.cornerRadius}, B2_PI * 1.5f, B2_PI * 2.0f},
        {{ layout.hw - layout.cornerRadius,  layout.hh - layout.cornerRadius}, 0, B2_PI * 0.5f},
        {{-layout.hw + layout.cornerRadius,  layout.hh - layout.cornerRadius}, B2_PI * 0.5f, B2_PI}
    };
    
    for (const auto& corner : corners) {
        CreateCornerArc(
            {layout.center.x + corner.offset.x, layout.center.y + corner.offset.y},
            layout.cornerRadius,
            corner.startAngle,
            corner.endAngle
        );
    }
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

void Arena::UpdateRenderCache(const RenderStyle& style) const {    
    float centerX = world.MetersToPixels(props.position.x);
    float centerY = world.MetersToPixels(props.position.y);
    float halfWidth = world.MetersToPixels(props.size.x * 0.5f);
    float halfHeight = world.MetersToPixels(props.size.y * 0.5f);
    float wallThickness = world.MetersToPixels(props.wallThickness);
    float cornerRadius = world.MetersToPixels(props.cornerRadius);
    renderCache.segments = std::clamp(props.bevelSegments * 4, 4, 32);
    
    // arena rectangles
    renderCache.outerRect = {
        centerX - halfWidth,
        centerY - halfHeight,
        halfWidth * 2,
        halfHeight * 2
    };
    
    renderCache.fieldRect = {
        renderCache.outerRect.x + wallThickness,
        renderCache.outerRect.y + wallThickness,
        renderCache.outerRect.width - 2 * wallThickness,
        renderCache.outerRect.height - 2 * wallThickness
    };
    
    auto normalizeRadius = [](float radius, float width, float height) {
        float minDim = std::min(width, height);
        return std::clamp(radius / (minDim * 0.5f), 0.0f, 1.0f);
    };
    
    renderCache.outerRadius = normalizeRadius(cornerRadius, renderCache.outerRect.width, renderCache.outerRect.height);
    renderCache.innerRadius = normalizeRadius(
        std::max(0.0f, cornerRadius - wallThickness),
        renderCache.fieldRect.width,
        renderCache.fieldRect.height
    );
    
    // field bounds
    renderCache.field = {
        centerX - halfWidth + wallThickness,
        centerX + halfWidth - wallThickness,
        centerY - halfHeight + wallThickness,
        centerY + halfHeight - wallThickness
    };
    
    // center circle and goal boxes
    renderCache.centerRadius = world.MetersToPixels(props.cornerRadius);
    renderCache.goalBoxDepth = 0.0f; 
    renderCache.goalBoxWidth = 0.0f;
    
    // goal geometries
    if (props.goalWidth > 0 && props.goalDepth > 0) {
        float goalWidth = world.MetersToPixels(props.goalWidth);
        float goalDepth = world.MetersToPixels(props.goalDepth);
        float halfGoalWidth = goalWidth * 0.5f;
        
        auto computeGoal = [&](Side side) -> RenderCache::GoalGeometry {
            bool isLeft = (side == Side::Left);
            float dir = static_cast<float>(side);
            float edgeX = centerX + dir * halfWidth;
            
            float outerX = isLeft ? edgeX - goalDepth : edgeX;
            float innerX = isLeft ? edgeX - goalDepth + wallThickness : edgeX - wallThickness;
            
            return {
                .outer = {
                    outerX,
                    centerY - halfGoalWidth - wallThickness,
                    goalDepth + (isLeft ? wallThickness : 0),
                    goalWidth + 2 * wallThickness
                },
                .inner = {
                    innerX,
                    centerY - halfGoalWidth,
                    goalDepth,
                    goalWidth
                },
                .goalLine = {
                    centerX - halfWidth - style.goalLineWidth + wallThickness,
                    centerY - halfGoalWidth,
                    style.goalLineWidth,
                    goalWidth
                },
            };
        };
        
        renderCache.leftGoal = computeGoal(Side::Left);
        renderCache.rightGoal = computeGoal(Side::Right);
    }
    
    renderCache.centerRadius = world.MetersToPixels(style.centerCircleRadius);
    renderCache.goalBoxDepth = world.MetersToPixels(props.goalDepth);
    renderCache.goalBoxWidth = world.MetersToPixels(props.goalWidth);
    cacheValid = true;
}

void Arena::Draw(const RenderStyle& style, int scoreA, int scoreB) {
    if (!cacheValid) UpdateRenderCache(style);
    
    // draw arena
    DrawRectangleRounded(renderCache.outerRect, renderCache.outerRadius, renderCache.segments, style.wallColour);
    DrawRectangleRounded(renderCache.fieldRect, renderCache.innerRadius, renderCache.segments, style.fieldColour);
    DrawFieldMarkings(renderCache, style);
    
    // draw goals
    if (props.goalWidth > 0 && props.goalDepth > 0) {
        DrawGoal(renderCache.leftGoal, style.teamAColour, style, scoreA);
        DrawGoal(renderCache.rightGoal, style.teamBColour, style, scoreB);
    }
}

void Arena::DrawGoal(const RenderCache::GoalGeometry& goal, Color teamColor, const RenderStyle& style, int score) const {
    // draw elements
    DrawRectangleRec(goal.outer, style.goalFrameColour);
    DrawRectangleRec(goal.inner, Fade(teamColor, style.goalInteriorAlpha));
    DrawRectangleRec(goal.goalLine, style.accentColour);
    
    // draw centered score text
    const char* scoreText = TextFormat("%d", score);
    Vector2 textSize = {
        static_cast<float>(MeasureText(scoreText, style.scoreFontSize)),
        static_cast<float>(style.scoreFontSize)
    };
    Vector2 textPos = {
        goal.inner.x + goal.inner.width / 2 - textSize.x / 2,
        goal.inner.y + goal.inner.height / 2 - textSize.y / 2
    };
    
    DrawText(scoreText, textPos.x + 2, textPos.y + 2, style.scoreFontSize, BLACK);
    DrawText(scoreText, textPos.x, textPos.y, style.scoreFontSize, teamColor);
}

void Arena::DrawFieldMarkings(const RenderCache& cache, const RenderStyle& style) const {
    // center line
    DrawLineEx(
        {(cache.field.left + cache.field.right) / 2, cache.field.top},
        {(cache.field.left + cache.field.right) / 2, cache.field.bottom},
        style.thickLineThickness,
        style.lineColour
    );
    
    // center circle
    float centerX = (cache.field.left + cache.field.right) / 2;
    float centerY = (cache.field.top + cache.field.bottom) / 2;
    DrawRing(
        {centerX, centerY},
        cache.centerRadius - 1.0f,
        cache.centerRadius + 1.0f,
        0, 360, 64, style.lineColour
    );
    
    // center spot
    DrawCircleV({centerX, centerY}, style.centerSpotRadius, style.accentColour);
    
    // goal boxes
    float halfBoxHeight = cache.goalBoxWidth * 0.5f;
    auto drawGoalBox = [&](float x) {
        DrawRectangleLinesEx(
            {x, centerY - halfBoxHeight, cache.goalBoxDepth, cache.goalBoxWidth},
            style.lineThickness, style.lineColour
        );
    };
    
    drawGoalBox(cache.field.left);
    drawGoalBox(cache.field.right - cache.goalBoxDepth);
}