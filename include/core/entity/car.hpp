#pragma once
#include "box2d/box2d.h"
#include "raylib/raylib.h"
#include "core/vfx/render_style.hpp"
#include "core/entity/car_properties.hpp"
#include "core/entity/entity.hpp"
#include "core/entity/tire.hpp"
#include "core/physics/world.hpp"
#include <vector>
#include <memory>
#include <algorithm>

class Car : public Entity {
private:
    // car properties
    const CarProperties& props;
   
    // tire system
    std::vector<std::unique_ptr<Tire>> tires;
    std::vector<b2JointId> tireJoints;
   
    // car state    
    float currentBoost;
    float currentBoostCooldown;
    bool isBoosting = false;

    float currentTraction;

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
        float angle = 0.0f,
        bool enablePreSolveEvents=false
    );
    ~Car();
    
    void Update(float deltaTime) override;
    void Draw(const RenderStyle& style, int teamId);
    
    // input setters
    inline void SetDriving(float input) { driveInput = input; }
    inline void SetSteering(float input) { steerInput = input; }
    inline void SetBoost(bool boosting) { boostActive = boosting; }
    
    // getters
    inline float CurrentBoost() const { return currentBoost; }
    inline float CurrentBoostRatio() const { return currentBoost / props.maxBoostAmount; }
    inline float CurrentBoostPercentage() const { return this->CurrentBoostRatio() * 100.0f; }
    inline void SetCurrentBoostRatio(float ratio) { currentBoost = ratio * props.maxBoostAmount; }
    
    inline float GetDriveInput() const { return driveInput; }
    inline float GetSteerInput() const { return steerInput; }
    inline bool GetBoostInput() const { return boostActive; }
    inline bool IsBoosting() const { return isBoosting; }
    inline const CarProperties& Properties() const { return props; }
    
    // tire access
    inline const std::vector<std::unique_ptr<Tire>>& GetTires() const { return tires; }
    inline size_t GetTireCount() const { return tires.size(); }
};