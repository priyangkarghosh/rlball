#pragma once
#include "core/physics/world.hpp"
#include "core/vfx/render_style.hpp"

class Entity {
protected:
    static int nextEntityId;

    World& world;
    b2BodyId bodyId;
    int entityId;

    void SetBodyUserData() {
        if (!b2Body_IsValid(bodyId)) return;
        b2Body_SetUserData(bodyId, this);
    }

public:
    Entity(World& world) : world(world), bodyId(b2_nullBodyId), entityId(nextEntityId++) {}
    Entity(World& world, int entityId) : world(world), bodyId(b2_nullBodyId), entityId(entityId) {}
    virtual ~Entity() = default;

    virtual void Draw(const RenderStyle& style) {};
    virtual void Update(float deltaTime) {}

    virtual inline int GetEntityId() const { return entityId; }
    virtual inline b2BodyId GetBodyId() const { return bodyId; }
    virtual inline bool IsValid() const { return b2Body_IsValid(bodyId); }
    virtual inline b2Vec2 Position() const { return b2Body_GetPosition(bodyId); }
    virtual inline b2Vec2 Velocity() const { return b2Body_GetLinearVelocity(bodyId); }
    virtual inline float Speed() const { return b2Length(b2Body_GetLinearVelocity(bodyId)); }
    virtual inline b2Rot Rotation() const { return b2Body_GetRotation(bodyId); }
    virtual inline float Angle() const { return b2Rot_GetAngle(this->Rotation()); }
    virtual inline float AngularVelocity() const { return b2Body_GetAngularVelocity(bodyId); }

    static Entity* FromBody(b2BodyId id) {
        if (!b2Body_IsValid(id)) return nullptr;
        return static_cast<Entity*>(b2Body_GetUserData(id));
    }
};