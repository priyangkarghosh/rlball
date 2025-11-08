#pragma once
#include "box2d/box2d.h"
#include "core/physics/world.hpp"
#include "core/physics/arena.hpp"
#include "core/entity/car.hpp"
#include "core/entity/ball.hpp"
#include "core/agent/agent.hpp"
#include "environment/packets/observation.hpp"
#include "environment/packets/response.hpp"
#include <memory>

enum Side {
    LEFT = 0,
    RIGHT = 1
};

struct AgentInput {
    float driveInput;
    float steerInput;
    bool boostActive;
};

class Simulation {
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
    
    // 
    void ApplyInput(const AgentInput& input, Car& car) {
        car.SetDriving(input.driveInput);
        car.SetSteering(input.steerInput);
        car.SetBoost(input.boostActive);
    }

    float CalculateReward(const Side side, const Car& car) const;
    
public:
    Simulation(float step=0.01666f);
    ~Simulation() {};

    void Reset();
    void Step(const AgentInput& a, const AgentInput& b);
    void GetObservations(PacketTypes::Observation& obsA, PacketTypes::Observation& obsB);
    void Draw();
};