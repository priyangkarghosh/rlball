#pragma once
#include "core/entity/car.hpp"
#include "core/entity/ball.hpp"
#include "core/physics/arena.hpp"
#include "environment/agent.hpp"
#include "python/Python.h"
#include <memory>
#include <vector>

class Agent {    
private:
    Car& car;

    bool initialized;
    PyObject* pModule;
    PyObject* pInferenceFunc;

    bool InitInference();
    AgentAction GetAction(std::vector<float> obs);
    std::vector<float> GetObservationVector(ArenaProperties& arenaProps, Car& player, Ball& ball);

public:
    Agent(Car& car);
    ~Agent();

    void Update(ArenaProperties& arenaProps, Car& player, Ball& ball);
};