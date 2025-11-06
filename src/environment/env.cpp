#include "environment/env.hpp"

// training environment for the agent
Env::Env(float step) : step(step) {
    // create the physics world
    world = std::make_unique<World>();

    // setup arena
    arenaProps = {
        .position = world->PixelsToMeters(b2Vec2{640.0f, 360.0f}),
        .size = world->PixelsToMeters(b2Vec2{760.0f, 560.0f}),
        .cornerRadius = world->PixelsToMeters(120.0f),
        .bevelSegments = 8,
        .goalWidth = world->PixelsToMeters(160.0f),
        .goalDepth = world->PixelsToMeters(100.0f),
        .wallThickness = 0.2f
    };
    arena = std::make_unique<Arena>(*world, arenaProps);
    
    // set up agents
    carProps = CarProperties{};

    agentA = std::make_unique<Car>(
        *world, carProps, 
        world->PixelsToMeters(b2Vec2{360.0f, 360.0f}), 0
    );

    agentB = std::make_unique<Car>(
        *world, carProps, 
        world->PixelsToMeters(b2Vec2{920.0f, 360.0f}), 0
    );
    
    // create the ball
    ball = std::make_unique<Ball>(
        *world, world->PixelsToMeters(b2Vec2{640.0f, 360.0f}), 
        world->PixelsToMeters(20.0f)
    );
}

void Env::Step() {
    // update physics
    agentA->Update(step);
    agentB->Update(step);
    
    // step the physics world
    world->Tick(step);
}