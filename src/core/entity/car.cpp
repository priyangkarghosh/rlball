#include "core/entity/car.hpp"
#define EPSILON 1e-5f

Car::Car(
    World& world, 
    const CarProperties& props, 
    b2Vec2 position, 
    float angle,
    bool enablePreSolveEvents
) : Entity(world),
    props(props)
{
    // get world id
    b2WorldId worldId = world.GetWorldId();

    // create dynamic body
    b2BodyDef bodyDef = b2DefaultBodyDef();
    bodyDef.type = b2_dynamicBody;
    bodyDef.position = position;
    bodyDef.rotation = b2MakeRot(angle);
    bodyId = b2CreateBody(worldId, &bodyDef);

    // create car shape using vertices from car shape
    const auto& vertices = props.shape.vertices;
    if (vertices.size() >= 3) {
        b2Vec2* vertexArray = new b2Vec2[vertices.size()];
        for (size_t i = 0; i < vertices.size(); ++i) vertexArray[i] = vertices[i];
        b2Hull hull = b2ComputeHull(vertexArray, (int)vertices.size());
        b2Polygon hitbox = b2MakePolygon(&hull, 0.0f);
        
        b2ShapeDef shapeDef = b2DefaultShapeDef();
        shapeDef.density = props.density;
        shapeDef.material.friction = 0.0f;
        shapeDef.material.restitution = props.restitution;
        shapeDef.enablePreSolveEvents = enablePreSolveEvents;
        b2CreatePolygonShape(bodyId, &shapeDef, &hitbox);
        delete[] vertexArray;
    }

    // create tires at specified positions
    const auto& tireConfigs = props.shape.tireConfigs;
    tires.reserve(tireConfigs.size());
    
    for (size_t i = 0; i < tireConfigs.size(); ++i) {
        const auto& config = tireConfigs[i];

        b2Vec2 tirePosition = b2Body_GetWorldPoint(bodyId, config.position);
        float tireAngle = b2Rot_GetAngle(b2Body_GetRotation(bodyId));
        auto tire = std::make_unique<Tire>(
            world,
            entityId,
            tirePosition, 
            tireAngle,                
            props.tireWidth, 
            props.tireHeight,
            config.steerable,
            enablePreSolveEvents
        );
    
        b2RevoluteJointDef jointDef = b2DefaultRevoluteJointDef();
        jointDef.bodyIdA = bodyId;
        jointDef.bodyIdB = tire->GetBodyId();
        jointDef.localAnchorA = config.position;
        jointDef.localAnchorB = {0, 0};
        jointDef.enableLimit = true;
        
        if (config.steerable) {
            jointDef.lowerAngle = -props.maxSteerAngle * DEG2RAD;
            jointDef.upperAngle = props.maxSteerAngle * DEG2RAD;
        } else {
            jointDef.lowerAngle = 0.0f;
            jointDef.upperAngle = 0.0f;
        }
        
        b2JointId jointId = b2CreateRevoluteJoint(worldId, &jointDef);
        tireJoints.push_back(jointId);
        tires.push_back(std::move(tire));
    }

    currentBoost = props.maxBoostAmount;
    SetBodyUserData();
}

Car::~Car() {
    for (auto jointId : tireJoints)
        if (b2Joint_IsValid(jointId)) b2DestroyJoint(jointId);
    if (b2Body_IsValid(bodyId)) b2DestroyBody(bodyId);
}

void Car::Update(float deltaTime) {
    // calculate steering angle
    float desiredAngle = steerInput * props.maxSteerAngle * DEG2RAD;

    // update all tires
    for (size_t i = 0; i < tires.size(); ++i) {
        auto& tire = tires[i];
        if (tire->steerable) b2RevoluteJoint_SetLimits(tireJoints[i], desiredAngle, desiredAngle);
        tire->Update(deltaTime, this->driveInput, this->isBoosting, props);
    }

    ApplyBoost(deltaTime);
}

void Car::ApplyBoost(float deltaTime) {
    if (boostActive && currentBoost > 0.0f) {
        // consume boost
        currentBoost -= props.boostConsumptionRate * deltaTime;
        currentBoost = std::max(currentBoost, 0.0f);
        isBoosting = true;
    } 

    // otherwise, regenerate
    else {
        // check if the user stopped boosting or ran out
        if (isBoosting) currentBoostCooldown = props.boostRegenDelay;
        isBoosting = false;
        
        // tick the cooldown or regen boost
        if (currentBoostCooldown > 0.0f)
            currentBoostCooldown -= deltaTime;
        else {
            currentBoostCooldown = 0.0f;
            currentBoost = std::min(
                currentBoost + props.boostRegenerationRate * deltaTime, 
                props.maxBoostAmount
            );
        }
    }
}

void Car::Draw(const RenderStyle& style, int teamId) {
    b2Vec2 carPosPixels = world.MetersToPixels(this->Position());
    float carAngle = this->Angle();
    float cosAngle = cosf(carAngle);
    float sinAngle = sinf(carAngle);
    
    // determine team color
    Color bodyColour = (teamId == 0) ? style.teamAColour : style.teamBColour;
    Color tireColour = style.deriveTireColourFromBody 
        ? ColorBrightness(bodyColour, style.tireColourDarkenAmount)
        : style.tireColour;
    Color tireHighlight = style.deriveTireColourFromBody
        ? ColorBrightness(tireColour, 0.4f)
        : style.tireHighlightColour;

    // boosting effect
    if (this->isBoosting) {
        DrawCircleV({carPosPixels.x, carPosPixels.y}, world.MetersToPixels(1.4f), ColorAlpha(ColorBrightness(bodyColour, 0.6f), 0.4f));
    }

    // draw car body
    const auto& vertices = props.shape.vertices;
    if (vertices.size() >= 3) {
        Vector2* screenVertices = new Vector2[vertices.size()];
        Vector2* shadowVertices = new Vector2[vertices.size()];
        
        for (size_t i = 0; i < vertices.size(); ++i) {
            float rotatedX = vertices[i].x * cosAngle - vertices[i].y * sinAngle;
            float rotatedY = vertices[i].x * sinAngle + vertices[i].y * cosAngle;
            
            screenVertices[i] = {
                carPosPixels.x + world.MetersToPixels(rotatedX),
                carPosPixels.y + world.MetersToPixels(rotatedY)
            };
            
            shadowVertices[i] = {
                screenVertices[i].x + style.shadowOffset.x,
                screenVertices[i].y + style.shadowOffset.y
            };
        }


        
        DrawTriangleFan(shadowVertices, vertices.size(), style.shadowColour);
        DrawTriangleFan(screenVertices, vertices.size(), bodyColour);
        
        for (size_t i = 0; i < vertices.size(); ++i) {
            size_t nextIndex = (i + 1) % vertices.size();
            DrawLineEx(screenVertices[i], screenVertices[nextIndex], style.carOutlineWidth, style.outlineColour);
        }
        
        delete[] screenVertices;
        delete[] shadowVertices;
    }
    
    // draw tires
    float tireWidthPixels = world.MetersToPixels(props.tireWidth);
    float tireHeightPixels = world.MetersToPixels(props.tireHeight);
    Vector2 tireOrigin = {tireWidthPixels / 2, tireHeightPixels / 2};
    Vector2 outlineOrigin = {tireOrigin.x + style.tireOutlineWidth * 0.5f, tireOrigin.y + style.tireOutlineWidth * 0.5f};
    
    for (size_t i = 0; i < tires.size(); ++i) {
        b2Vec2 tirePosPixels = world.MetersToPixels(tires[i]->Position());
        float tireAngleDeg = tires[i]->Angle() * RAD2DEG;
        
        Rectangle tireRect = {tirePosPixels.x, tirePosPixels.y, tireWidthPixels, tireHeightPixels};
        Rectangle outlineRect = {tirePosPixels.x, tirePosPixels.y, tireWidthPixels + style.tireOutlineWidth, tireHeightPixels + style.tireOutlineWidth};
        Rectangle shadowRect = {tirePosPixels.x + style.shadowOffset.x, tirePosPixels.y + style.shadowOffset.y, tireWidthPixels, tireHeightPixels};
        
        DrawRectanglePro(shadowRect, tireOrigin, tireAngleDeg, Fade(BLACK, style.tireShadowAlpha));
        DrawRectanglePro(outlineRect, outlineOrigin, tireAngleDeg, style.outlineColour);
        DrawRectanglePro(tireRect, tireOrigin, tireAngleDeg, tireColour);
        
        if (style.showTireHighlights) {
            Rectangle highlightRect = {tirePosPixels.x, tirePosPixels.y, tireWidthPixels * 0.3f, tireHeightPixels * 0.3f};
            DrawRectanglePro(highlightRect, tireOrigin, tireAngleDeg, tireHighlight);
        }
    }

    // Draw player and AI labels
    if (teamId == 0)
        DrawText("P1", carPosPixels.x, carPosPixels.y - world.MetersToPixels(1.0f), 20, WHITE);
    else 
        DrawText("AI", carPosPixels.x, carPosPixels.y - world.MetersToPixels(1.0f), 20, WHITE);
   
}