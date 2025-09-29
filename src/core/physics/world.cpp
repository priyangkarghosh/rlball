#include "box2d\box2d.h"
#include "raylib\raylib.h"
#include "core\physics\world.hpp"

World::World(const int substeps) : substeps(substeps) {
    // create b2d world with no gravity
    b2WorldDef worldDef = b2DefaultWorldDef();
    worldDef.gravity = (b2Vec2){0.0f, 0.0f};
    worldId = b2CreateWorld(&worldDef);
}

World::~World() {
    // destroy the Box2D world
    if (b2World_IsValid(worldId)) b2DestroyWorld(worldId);
}

// **THIS SHOULD ONLY BE CALLED FROM THE 'FixedUpdate' METHOD
void World::Tick(float deltaTime) {
    b2World_Step(worldId, deltaTime, this->substeps);
}

// getters
b2WorldId World::GetWorldId() {
    return this->worldId;
}

// Conversion methods - Pixels to Box2D meters
float World::PixelsToMeters(float pixels) const {
    return pixels / pixelsPerMeter;
}

b2Vec2 World::PixelsToMeters(b2Vec2 pixels) const {
    return (b2Vec2){
        pixels.x / pixelsPerMeter,
        pixels.y / pixelsPerMeter
    };
}

b2Vec2 World::PixelsToMeters(float x, float y) const {
    return (b2Vec2){
        x / pixelsPerMeter,
        y / pixelsPerMeter
    };
}

// conversion methods
float World::MetersToPixels(float meters) const {
    return meters * pixelsPerMeter;
}

b2Vec2 World::MetersToPixels(b2Vec2 meters) const {
    return (b2Vec2){
        meters.x * pixelsPerMeter,
        meters.y * pixelsPerMeter
    };
}

b2Vec2 World::MetersToPixels(float x, float y) const {
    return (b2Vec2){
        x * pixelsPerMeter,
        y * pixelsPerMeter
    };
}

Vector2 World::PixelsToMeters(Vector2 pixels) const {
    return (Vector2){
        pixels.x / pixelsPerMeter,
        pixels.y / pixelsPerMeter
    };
}

Vector2 World::MetersToPixels(Vector2 meters) const {
    return (Vector2){
        meters.x * pixelsPerMeter,
        meters.y * pixelsPerMeter
    };
}