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
#include <iostream>
#include <random>

enum Side {
    LEFT = 0,
    RIGHT = 1,
    NONE = 2,
};

struct Zone {
    b2Vec2 min;
    b2Vec2 max;
};

struct ShotState {
    Side shooter;
    bool possibleShot;

    bool activeShot;
    float timestamp;

    bool shotRewarded;
};

struct SaveState {
    Side saver;
    bool possibleSave;
    bool activeSave;
};

class Simulation {
private:
    // current sim iteration
    int iteration = 0;

    // physics world
    const float step;
    std::unique_ptr<World> world;

    // randomness
    std::mt19937 rng;
    std::uniform_real_distribution<float> unitDist{0.0f, 1.0f};

    // arena
    ArenaProperties arenaProps;
    std::unique_ptr<Arena> arena; 
    std::vector<Zone> zones;

    // game objects
    CarProperties carProps;
    std::unique_ptr<Car> agentA;
    std::unique_ptr<Car> agentB;

    // agent controller
    std::unique_ptr<Agent> agent;

    // ball
    std::unique_ptr<Ball> ball;

    // state variables
    Side scorer;
    ShotState shotAttempt;
    SaveState saveAttempt;
    double currentTime;

    // ball tracking
    float previousBallSpeed;
    b2Vec2 previousBallVelocity;
    double previousBallContactTime;
    int previousBallContactEntity;

    bool shotOnLeftGoal;
    bool shotOnRightGoal;

    // agent tracking
    float previousDistToBallA;
    float previousBallToGoalDistA;
    float previousBallToOwnGoalDistA;

    float previousDistToBallB;
    float previousBallToGoalDistB;
    float previousBallToOwnGoalDistB;

    // 
    void ApplyInput(const AgentAction& input, Car& car) {
        car.SetDriving(input.driveInput);
        car.SetSteering(input.steerInput);
        car.SetBoost(input.boostActive);
    }

    void GenerateZones(float safetyMargin=0.67f);
    float CalculateReward(const Side side, const Car& car);
    AgentObservation GetObservation(const Side side, const Car& self, const Car& opp) const;

    void UpdateSaveState(); void UpdateShotState(); bool IsShotOnGoal(Side shooter);
    static bool PreSolveCallback(b2ShapeId shapeIdA, b2ShapeId shapeIdB, b2Manifold* manifold, void* context);
    
public:
    Simulation(float step=0.01666f);
    ~Simulation() {};

    void Reset();
    std::optional<Packets::Step> Step(const AgentAction& a, const AgentAction& b);
    void Draw();
};