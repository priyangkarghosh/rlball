#include "stdio.h"
#include "box2d/box2d.h"
#include "core/entity/car.hpp"
#include "core/entity/tire.hpp"
#include <cmath>

#define EPSILON 1e-5f

Car::Car(
    World* world, 
    const CarProperties* props, 
    b2Vec2 position, 
    float angle
) : world(world),
    worldId(world->GetWorldId()),
    props(props) 
{
    // create dynamic body
    b2BodyDef bodyDef = b2DefaultBodyDef();
    bodyDef.type = b2_dynamicBody;
    bodyDef.position = position;
    bodyDef.rotation = b2MakeRot(angle);
    bodyId = b2CreateBody(worldId, &bodyDef);

    // create car shape using vertices from car shape
    const auto& vertices = props->shape.vertices;
    if (vertices.size() >= 3) {
        b2Vec2* vertexArray = new b2Vec2[vertices.size()];
        for (size_t i = 0; i < vertices.size(); ++i) vertexArray[i] = vertices[i];
        b2Hull hull = b2ComputeHull(vertexArray, (int)vertices.size());
        b2Polygon hitbox = b2MakePolygon(&hull, 0.0f);
        
        b2ShapeDef shapeDef = b2DefaultShapeDef();
        shapeDef.density = props->density;
        shapeDef.material.friction = 0.0f;
        shapeDef.material.restitution = props->restitution;
        b2CreatePolygonShape(bodyId, &shapeDef, &hitbox);
        delete[] vertexArray;
    }

    // create tires at specified positions
    const auto& tireConfigs = props->shape.tireConfigs;
    tires.reserve(tireConfigs.size());
    
    for (size_t i = 0; i < tireConfigs.size(); ++i) {
        const auto& config = tireConfigs[i];

        b2Vec2 tirePosition = b2Body_GetWorldPoint(bodyId, config.position);
        float tireAngle = b2Rot_GetAngle(b2Body_GetRotation(bodyId));
        auto tire = std::make_unique<Tire>(
            worldId, 
            tirePosition, 
            tireAngle,                
            props->tireWidth, 
            props->tireHeight,
            config.steerable
        );
    
        b2RevoluteJointDef jointDef = b2DefaultRevoluteJointDef();
        jointDef.bodyIdA = bodyId;
        jointDef.bodyIdB = tire->bodyId;
        jointDef.localAnchorA = config.position;
        jointDef.localAnchorB = {0, 0};
        jointDef.enableLimit = true;
        
        if (config.steerable) {
            jointDef.lowerAngle = -props->maxSteerAngle * DEG2RAD;
            jointDef.upperAngle = props->maxSteerAngle * DEG2RAD;
        } else {
            jointDef.lowerAngle = 0.0f;
            jointDef.upperAngle = 0.0f;
        }
        
        b2JointId jointId = b2CreateRevoluteJoint(worldId, &jointDef);
        tireJoints.push_back(jointId);
        tires.push_back(std::move(tire));
    }

    currentBoost = props->maxBoostAmount;
}

Car::~Car() {
    for (auto jointId : tireJoints)
        if (b2Joint_IsValid(jointId)) b2DestroyJoint(jointId);
    if (b2Body_IsValid(bodyId)) b2DestroyBody(bodyId);
}

void Car::Update(float deltaTime) {
    // calculate steering angle
    float desiredAngle = steerInput * props->maxSteerAngle * DEG2RAD;

    // update all tires
    for (size_t i = 0; i < tires.size(); ++i) {
        auto& tire = tires[i];
        if (tire->steerable) b2RevoluteJoint_SetLimits(tireJoints[i], desiredAngle, desiredAngle);
        tire->Update(deltaTime, this->driveInput, this->isBoosting, const_cast<CarProperties*>(props));
    }

    ApplyBoost(deltaTime);
}

void Car::ApplyBoost(float deltaTime) {
    if (!boostActive || currentBoost <= 0.0f) {
        isBoosting = false;
        return;
    }

    currentBoost -= props->boostConsumptionRate * deltaTime;
    currentBoost = std::max(0.0f, currentBoost);
    isBoosting = (currentBoost > 0.0f);
}

void Car::Draw(Color bodyColour, Color tireColour, float outlineWidth) {
    b2Vec2 carPosPixels = world->MetersToPixels(this->Position());
    float carAngle = this->Angle();
    float cosAngle = cosf(carAngle);
    float sinAngle = sinf(carAngle);
    
    const Vector2 SHADOW_OFFSET = {2.0f, 2.0f};
    
    // draw car body
    const auto& vertices = props->shape.vertices;
    if (vertices.size() >= 3) {
        Vector2* screenVertices = new Vector2[vertices.size()];
        Vector2* shadowVertices = new Vector2[vertices.size()];
        
        for (size_t i = 0; i < vertices.size(); ++i) {
            float rotatedX = vertices[i].x * cosAngle - vertices[i].y * sinAngle;
            float rotatedY = vertices[i].x * sinAngle + vertices[i].y * cosAngle;
            
            screenVertices[i] = {
                carPosPixels.x + world->MetersToPixels(rotatedX),
                carPosPixels.y + world->MetersToPixels(rotatedY)
            };
            
            shadowVertices[i] = {
                screenVertices[i].x + SHADOW_OFFSET.x,
                screenVertices[i].y + SHADOW_OFFSET.y
            };
        }
        
        DrawTriangleFan(shadowVertices, vertices.size(), Fade(BLACK, 0.3f));
        DrawTriangleFan(screenVertices, vertices.size(), bodyColour);
        
        for (size_t i = 0; i < vertices.size(); ++i) {
            size_t nextIndex = (i + 1) % vertices.size();
            DrawLineEx(screenVertices[i], screenVertices[nextIndex], outlineWidth, BLACK);
        }
        
        delete[] screenVertices;
        delete[] shadowVertices;
    }
    
    // draw tires
    float tireWidthPixels = world->MetersToPixels(props->tireWidth);
    float tireHeightPixels = world->MetersToPixels(props->tireHeight);
    Vector2 tireOrigin = {tireWidthPixels / 2, tireHeightPixels / 2};
    Vector2 outlineOrigin = {tireOrigin.x + outlineWidth * 0.5f, tireOrigin.y + outlineWidth * 0.5f};
    
    for (size_t i = 0; i < tires.size(); ++i) {
        b2Vec2 tirePosPixels = world->MetersToPixels(tires[i]->Position());
        float tireAngleDeg = tires[i]->Angle() * RAD2DEG;
        
        Rectangle tireRect = {tirePosPixels.x, tirePosPixels.y, tireWidthPixels, tireHeightPixels};
        Rectangle outlineRect = {tirePosPixels.x, tirePosPixels.y, tireWidthPixels + outlineWidth, tireHeightPixels + outlineWidth};
        Rectangle highlightRect = {tirePosPixels.x, tirePosPixels.y, tireWidthPixels * 0.3f, tireHeightPixels * 0.3f};
        Rectangle shadowRect = {tirePosPixels.x + SHADOW_OFFSET.x, tirePosPixels.y + SHADOW_OFFSET.y, tireWidthPixels, tireHeightPixels};
        
        DrawRectanglePro(shadowRect, tireOrigin, tireAngleDeg, Fade(BLACK, 0.35f));
        DrawRectanglePro(outlineRect, outlineOrigin, tireAngleDeg, BLACK);
        DrawRectanglePro(tireRect, tireOrigin, tireAngleDeg, tireColour);
        DrawRectanglePro(highlightRect, tireOrigin, tireAngleDeg, ColorBrightness(tireColour, 0.4f));
    }
}