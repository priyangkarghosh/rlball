#include "stdio.h"
#include "box2d/box2d.h"
#include "core/entity/car.hpp"
#include "core/entity/tire.hpp"
#include <cmath>

#define EPSILON 1e-5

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
    bodyDef.angularDamping = props->angularDamping;
    bodyDef.linearDamping = props->linearDamping;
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
    // Clean up joints
    for (auto jointId : tireJoints) {
        if (b2Joint_IsValid(jointId)) {
            b2DestroyJoint(jointId);
        }
    }
    
    // Tires will be automatically destroyed by their destructors
    
    // Destroy car body
    if (b2Body_IsValid(bodyId)) {
        b2DestroyBody(bodyId);
    }
}

void Car::Update(float deltaTime) {
    // Update steering for front wheels
    UpdateSteering();

    // Update all tires
    for (auto& tire : tires) {
        tire->UpdateTraction(false, const_cast<CarProperties*>(props));
        tire->UpdateDrive(driveInput, const_cast<CarProperties*>(props));
    }


    // Apply car-level physics
    //if (boostActive && currentBoost > 0)
    //    ApplyBoost(deltaTime);
    //LimitSpeed();
}

b2Vec2 Car::GetForwardVelocity() {
    b2Vec2 normal = b2Body_GetWorldVector(bodyId, (b2Vec2){0, 1});  // Fixed: consistent forward vector
    return b2MulSV(b2Dot(normal, this->Velocity()), normal);
}

b2Vec2 Car::GetLateralVelocity() {
    b2Vec2 normal = b2Body_GetWorldVector(bodyId, (b2Vec2){1, 0});
    return b2MulSV(b2Dot(normal, this->Velocity()), normal);
}

void Car::UpdateSteering() {
    // Steering parameters
    float lockAngle = props->maxSteerAngle;  // Use from properties (already in radians)
    
    // Calculate desired angle based on input
    float desiredAngle = 0.0f;
    if (fabs(steerInput) > 0.01f) {
        desiredAngle = steerInput * lockAngle;  // steerInput is -1 to 1
       
        // Optional: Reduce steering at high speed
        b2Vec2 forwardVel = GetForwardVelocity();
        float speed = b2Length(forwardVel);
        if (speed > props->maxForwardSpeed * 0.8f) {
            desiredAngle *= props->highSpeedSteerReduction;
        }
       
        // Optional: Reverse steering when going backwards
        b2Vec2 forwardNormal = b2Body_GetWorldVector(bodyId, (b2Vec2){0, 1});
        float forwardSpeed = b2Dot(forwardNormal, b2Body_GetLinearVelocity(bodyId));
        if (forwardSpeed < -0.5f) {  // Going backwards
            desiredAngle = -desiredAngle;
        }
    }
   
    // Apply steering to front wheels only (first 2 joints)
    for (size_t i = 0; i < 2 && i < tireJoints.size(); ++i) {
        // Get current angle of the joint
        float currentAngle = b2RevoluteJoint_GetAngle(tireJoints[i]);
       
        // Calculate angle difference
        float angleDiff = desiredAngle - currentAngle;
        
        // Normalize angle difference to [-π, π]
        while (angleDiff > B2_PI) angleDiff -= 2.0f * B2_PI;
        while (angleDiff < -B2_PI) angleDiff += 2.0f * B2_PI;
        
        // Use motor to drive to desired angle
        float motorSpeed = angleDiff * 10.0f;  // Proportional control - adjust multiplier for responsiveness
        
        // Clamp motor speed for realistic steering
        float maxSteerSpeed = 5.0f;  // radians/sec - adjust as needed
        motorSpeed = b2ClampFloat(motorSpeed, -maxSteerSpeed, maxSteerSpeed);
        
        // Apply motor settings
        b2RevoluteJoint_EnableMotor(tireJoints[i], true);
        b2RevoluteJoint_SetMotorSpeed(tireJoints[i], motorSpeed);
        b2RevoluteJoint_SetMaxMotorTorque(tireJoints[i], props->steerTorque);
        
        // Set limits to prevent over-rotation
        b2RevoluteJoint_EnableLimit(tireJoints[i], true);
        b2RevoluteJoint_SetLimits(tireJoints[i], -lockAngle, lockAngle);
    }
}

void Car::ApplyBoost(float deltaTime) {
    if (currentBoost <= 0.0f) {
        isBoosting = false;
        return;
    }

    currentBoost -= props->boostConsumptionRate * deltaTime;
    currentBoost = std::max(0.0f, currentBoost);

    if (driveInput > 0.0f && currentBoost > 0.0f) {
        isBoosting = true;
        b2Vec2 forward = b2Body_GetWorldVector(bodyId, (b2Vec2){0, 1});  // Fixed: consistent forward
        b2Vec2 boostForceVec = b2MulSV(props->boostForce, forward);
        b2Body_ApplyForceToCenter(bodyId, boostForceVec, true);
    } else {
        isBoosting = false;
    }
}
