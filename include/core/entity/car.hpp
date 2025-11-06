#pragma once
#include "box2d/box2d.h"
#include "raylib/raylib.h"
#include "core/vfx/render_style.hpp"
#include "core/entity/car_properties.hpp"
#include "core/entity/tire.hpp"
#include "core/physics/world.hpp"
#include <vector>
#include <memory>

class Car {
private:
    // world reference
    World& world;

    // car properties
    b2BodyId bodyId;
    const CarProperties& props;
   
    // tire system
    std::vector<std::unique_ptr<Tire>> tires;
    std::vector<b2JointId> tireJoints;
   
    // car state
    float currentBoost;
    float currentTraction;
    bool isBoosting = false;
   
    // input state
    float driveInput = 0.0f;
    float steerInput = 0.0f;
    bool boostActive = false;
    
    // internal update methods
    void ApplyBoost(float deltaTime);

public:
    Car(
        World& world,
        const CarProperties& props,
        b2Vec2 position,
        float angle = 0.0f
    );
    ~Car();
    
    void Update(float deltaTime);
    void Draw(const RenderStyle& style, int teamId);
    
    // input setters
    inline void SetDriving(float input) { driveInput = input; }
    inline void SetSteering(float input) { steerInput = input; }
    inline void SetBoost(bool boosting) { boostActive = boosting; }
    
    // getters
    inline b2Vec2 Position() const { return b2Body_GetPosition(bodyId); }
    inline b2Vec2 Velocity() const { return b2Body_GetLinearVelocity(bodyId); }
    inline float Speed() const { return b2Length(b2Body_GetLinearVelocity(bodyId)); }
    inline b2Rot Rotation() const { return b2Body_GetRotation(bodyId); }
    inline float Angle() const { return b2Rot_GetAngle(this->Rotation()); }
    inline float AngularVelocity() const { return b2Body_GetAngularVelocity(bodyId); }
    inline float CurrentBoost() const { return currentBoost; }
    inline float CurrentBoostRatio() const { return currentBoost / props.maxBoostAmount; }
    inline float CurrentBoostPercentage() const { return this->CurrentBoostRatio() * 100.0f; }
    
    inline float GetDriveInput() const { return driveInput; }
    inline float GetSteerInput() const { return steerInput; }
    inline bool IsBoosting() const { return isBoosting; }
    inline const CarProperties& Properties() const { return props; }
    inline b2BodyId GetBodyId() const { return bodyId; }
    
    // tire access
    inline const std::vector<std::unique_ptr<Tire>>& GetTires() const { return tires; }
    inline size_t GetTireCount() const { return tires.size(); }
};