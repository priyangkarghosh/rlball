#pragma once
#include "box2d/box2d.h"
#include "core/physics/world.hpp"
#include "core/physics/arena.hpp"
#include "core/entity/car.hpp"
#include "core/entity/ball.hpp"
#include "core/agent/agent.hpp"
#include "environment/agent.hpp"
#include "environment/packets/step.hpp"
#include "environment/packets/response.hpp"
#include <optional>
#include <memory>

enum Side {
    LEFT = 0,
    RIGHT = 1,
    NONE = 2,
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

    // state variables
    Side scorer;
    double currentTime;

    // ball tracking
    double previousBallContactTime;
    int previousBallContactEntity;
    
    // 
    void ApplyInput(const AgentAction& input, Car& car) {
        car.SetDriving(input.driveInput);
        car.SetSteering(input.steerInput);
        car.SetBoost(input.boostActive);
    }

    float CalculateReward(const Side side, const Car& car) const;
    AgentObservation GetObservation(const Side side, const Car& self, const Car& opp) const;
    static bool PreSolveCallback(b2ShapeId shapeIdA, b2ShapeId shapeIdB, b2Manifold* manifold, void* context);
    
public:
    Simulation(float step=0.01666f);
    ~Simulation() {};

    void Reset();
    std::optional<Packets::Step> Step(const AgentAction& a, const AgentAction& b);
    void Draw();
};