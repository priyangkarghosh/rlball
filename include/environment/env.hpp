#pragma once
#include "box2d/box2d.h"
#include "core/physics/world.hpp"
#include "core/physics/arena.hpp"
#include "core/entity/car.hpp"
#include "core/entity/ball.hpp"
#include "core/agent/agent.hpp"
#include <memory>

class Env {
private:
    // physics world
    const float step;
    std::unique_ptr<World> world;

    // game objects
    CarProperties carProps;
    std::unique_ptr<Car> agentA;
    std::unique_ptr<Car> agentB;

    // agent controller
    std::unique_ptr<Agent> agent;

    // ball
    std::unique_ptr<Ball> ball;

    // arena
    ArenaProperties arenaProps;
    std::unique_ptr<Arena> arena;   
    
public:
    Env(float step=0.01666f);
    ~Env() {};

    void Step();
};