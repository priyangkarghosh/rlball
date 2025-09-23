#include "stdio.h"
#include "box2d/box2d.h"
#include "core/entity/car.hpp"
#include "core/entity/tire.hpp"
#include <cmath>

#define EPSILON 1e-5f

Car::Car(
    const b2WorldId worldId, 
    const CarProperties* props, 
    b2Vec2 position, 
    float angle
) : worldId(worldId), props(props) {
    // create dynamic body
    b2BodyDef bodyDef = b2DefaultBodyDef();
    bodyDef.type = b2_dynamicBody;
    bodyDef.position = position;
    bodyDef.rotation = b2MakeRot(angle);
    bodyId = b2CreateBody(worldId, &bodyDef);

    // create car shape using vertices from CarShape
    const auto& vertices = props->shape.vertices;
    if (vertices.size() >= 3) {
        // Convert std::vector to array for Box2D
        b2Vec2* vertexArray = new b2Vec2[vertices.size()];
        for (size_t i = 0; i < vertices.size(); ++i) {
            vertexArray[i] = vertices[i];
        }
        
        b2Hull hull = b2ComputeHull(vertexArray, (int)vertices.size());
        b2Polygon hitbox = b2MakePolygon(&hull, 0.0f);
        
        b2ShapeDef shapeDef = b2DefaultShapeDef();
        shapeDef.density = props->density;
        shapeDef.material.friction = props->friction;
        shapeDef.material.restitution = props->restitution;
        b2CreatePolygonShape(bodyId, &shapeDef, &hitbox);
        
        delete[] vertexArray;
    }

    // create tires at specified positions
    const auto& tirePositions = props->shape.tirePositions;
    tires.reserve(tirePositions.size());
    
    for (size_t i = 0; i < tirePositions.size(); ++i) {
        const auto& tirePos = tirePositions[i];
    
        // Convert tire position to world space
        b2Vec2 worldTirePos = b2Body_GetWorldPoint(bodyId, tirePos);
        float worldAngle = b2Rot_GetAngle(b2Body_GetRotation(bodyId));
    
        // Create tire using dimensions from CarProperties
        auto tire = std::make_unique<Tire>(worldId, worldTirePos, worldAngle,
                                        props->tireWidth, props->tireHeight);
    
        b2RevoluteJointDef jointDef = b2DefaultRevoluteJointDef();
        jointDef.bodyIdA = bodyId;
        jointDef.bodyIdB = tire->bodyId;
        jointDef.localAnchorA = tirePos;
        jointDef.localAnchorB = {0, 0};
        
        // Only front wheels (first 2) should be steerable
        if (i < 2) {
            // Front wheels - enable steering
            jointDef.enableLimit = true;
            jointDef.lowerAngle = -props->maxSteerAngle;
            jointDef.upperAngle = props->maxSteerAngle;
            
            // Enable motor for steering control
            jointDef.enableMotor = true;
            jointDef.maxMotorTorque = props->steerTorque;
            jointDef.motorSpeed = 0.0f;  // Will be set in UpdateSteering()
        } else {
            // Rear wheels - fixed position (no steering)
            jointDef.enableLimit = true;
            jointDef.lowerAngle = 0.0f;
            jointDef.upperAngle = 0.0f;
            jointDef.enableMotor = false;
        }
        
        b2JointId jointId = b2CreateRevoluteJoint(worldId, &jointDef);
        tireJoints.push_back(jointId);
        tires.push_back(std::move(tire));
    }

    // initialize state
    currentTraction = props->defaultTraction;
    currentBoost = props->maxBoostAmount;
}

Car::~Car() {
    // clean up joints
    for (auto jointId : tireJoints) {
        if (b2Joint_IsValid(jointId)) b2DestroyJoint(jointId);
    }
    
    // destroy car body
    if (b2Body_IsValid(bodyId)) b2DestroyBody(bodyId);
}

void Car::Update(float deltaTime) {
    // update steering for front wheels
    UpdateSteering();

    // update all tires
    for (auto& tire : tires) {
        tire->Update(
            this->driveInput, 
            this->driftActive, 
            this->isBoosting, 
            const_cast<CarProperties*>(props)
        );
    }

    // apply car-level physics
    ApplyBoost(deltaTime);
}

#define DEG2RAD (B2_PI / 180.0f)
void Car::UpdateSteering() {
    // base steering parametres
    float lockAngle = props->maxSteerAngle * DEG2RAD;
    float steerSpeed = 10.0f;
    float maxMotorSpeed = 50.0f;
    float motorTorque = props->steerTorque;

    // velocity calculations
    b2Vec2 linearVelocity = b2Body_GetLinearVelocity(bodyId);
    float speed = b2Length(linearVelocity);

    b2Vec2 forwardNormal = b2Body_GetWorldVector(bodyId, (b2Vec2){0, 1});
    float forwardSpeed = b2Dot(forwardNormal, linearVelocity);

    b2Vec2 lateralNormal = b2Body_GetWorldVector(bodyId, (b2Vec2){1, 0});
    float lateralSpeed = b2Dot(lateralNormal, linearVelocity);

    // drift adjustments
    if (driftActive) {
        lockAngle = props->maxDriftSteerAngle * DEG2RAD;
        steerSpeed *= 2.0f;
        maxMotorSpeed *= 2.0f;
        motorTorque *= 1.5f;
        if (speed < props->maxForwardSpeed * 0.3f)
            lockAngle *= 1.2f;
    }

    // desired steering angle
    float desiredAngle = (fabs(steerInput) > 0.01f) ? steerInput * lockAngle : 0.0f;

    // steering reduction
    float speedThreshold = driftActive ?
        props->maxForwardSpeed * 0.95f : props->maxForwardSpeed * 0.8f;
    if (speed > speedThreshold) {
        float reductionFactor = driftActive ?
            props->highSpeedSteerReduction + 0.2f : props->highSpeedSteerReduction;

        desiredAngle *= b2ClampFloat(reductionFactor, 0.3f, 1.0f);
    }

    // apply steering to front tires
    for (size_t i = 0; i < 2 && i < tireJoints.size(); ++i) {
        float currentAngle = b2RevoluteJoint_GetAngle(tireJoints[i]);
        float angleDiff    = desiredAngle - currentAngle;

        // normalize difference
        while (angleDiff >  B2_PI) angleDiff -= 2.0f * B2_PI;
        while (angleDiff < -B2_PI) angleDiff += 2.0f * B2_PI;

        float motorSpeed = b2ClampFloat(angleDiff * steerSpeed, -maxMotorSpeed, maxMotorSpeed);

        b2RevoluteJoint_EnableMotor(tireJoints[i], true);
        b2RevoluteJoint_SetMotorSpeed(tireJoints[i], motorSpeed);
        b2RevoluteJoint_SetMaxMotorTorque(tireJoints[i], motorTorque);

        b2RevoluteJoint_EnableLimit(tireJoints[i], true);
        b2RevoluteJoint_SetLimits(tireJoints[i], -lockAngle, lockAngle);
    }
}

void Car::ApplyBoost(float deltaTime) {
    if (!boostActive || currentBoost <= 0.0f) {
        isBoosting = false;
        return;
    }

    currentBoost -= props->boostConsumptionRate * deltaTime;
    currentBoost  = std::max(0.0f, currentBoost);
    isBoosting = (currentBoost > 0.0f);
}
