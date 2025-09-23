#pragma once
#include "box2d/box2d.h"
#include "core/entity/car_properties.hpp"

class Tire {
private:
    // physics bodies
    const b2WorldId worldId;

    // vars
    float targetSpeed = 0.0;

    // internal methods
    void UpdateTargetSpeed(float driveInput, bool isBoosting, CarProperties* props);
    void UpdateTraction(bool isDrifting, CarProperties* props);
    void UpdateDrive(float driveInput, bool isDrifting, bool isBoosting, CarProperties* props);

public:
    b2BodyId bodyId;
    Tire(
        const b2WorldId worldId, 
        b2Vec2 position, float angle=0.0f,
        float width=0.2f, float height=0.2f
    );
    ~Tire() { b2DestroyBody(bodyId); };

    void Update(float driveInput, bool isDrifting, bool isBoosting, CarProperties* props);
};