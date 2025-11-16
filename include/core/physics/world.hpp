#pragma once
#include "box2d/box2d.h"
#include "raylib/raylib.h"

class World {
    private:
        const b2WorldId worldId;
        const int substeps;
        static constexpr float pixelsPerMeter = 36.0f;
    
    public:
        // constructors
        World(const int substeps=4);
        ~World();

        // api
        void Tick(float deltaTime);

        // conversion functions
        float PixelsToMeters(float pixels) const;
        b2Vec2 PixelsToMeters(b2Vec2 pixels) const;
        b2Vec2 PixelsToMeters(float x, float y) const;
        
        float MetersToPixels(float meters) const;
        b2Vec2 MetersToPixels(b2Vec2 meters) const;
        b2Vec2 MetersToPixels(float x, float y) const;
        
        Vector2 PixelsToMeters(Vector2 pixels) const;
        Vector2 MetersToPixels(Vector2 meters) const;

        // rendering helpers
        void DrawB2Shape(b2ShapeId shapeId, b2Transform transform);

        // getters
        b2WorldId GetWorldId() const;
};