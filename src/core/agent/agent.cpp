#include "core/agent/agent.hpp"
#include <iostream>

Agent::Agent(Car& car)
: car(car),
  pModule(nullptr),
  pInferenceFunc(nullptr),
  initialized(false)
{
    initialized = InitInference();
    if (!initialized) std::cerr << "WARNING: Agent failed to initialize" << std::endl;
}

Agent::~Agent() {
    Py_XDECREF(pInferenceFunc);
    Py_XDECREF(pModule);
}

bool Agent::InitInference() {
    // python should've already been init in main
    if (!Py_IsInitialized()) {
        std::cerr << "ERROR: Python not initialized! Must call Py_Initialize() in main." << std::endl;
        return false;
    }
    
    // get the loaded module
    PyObject* pSysModules = PyImport_GetModuleDict();
    PyObject* pModuleName = PyUnicode_FromString("eval");
    pModule = PyDict_GetItem(pSysModules, pModuleName);
    Py_DECREF(pModuleName);
    if (pModule == nullptr) {
        std::cerr << "ERROR: inference module not loaded, make sure it was imported in main." << std::endl;
        return false;
    }
    
    // increment ref count
    Py_INCREF(pModule);
    
    // get the run_inference function
    pInferenceFunc = PyObject_GetAttrString(pModule, "run_inference");
    if (pInferenceFunc == nullptr || !PyCallable_Check(pInferenceFunc)) {
        if (PyErr_Occurred()) { PyErr_Print(); }
        std::cerr << "ERROR: Cannot find run_inference function" << std::endl;
        Py_XDECREF(pInferenceFunc);
        pInferenceFunc = nullptr;
        return false;
    }
    
    std::cout << "Agent initialized successfully!" << std::endl;
    return true;
}

AgentAction Agent::GetAction(std::vector<float> obs) {
    AgentAction action = {0, 0, 0}; // default
    
    if (!initialized) {
        std::cerr << "ERROR: Agent not initialized!" << std::endl;
        return action;
    }

	// convert observation vector to python list
    PyObject* pObservation = PyList_New(obs.size());
    for (size_t i = 0; i < obs.size(); i++) PyList_SetItem(pObservation, i, PyFloat_FromDouble(obs[i]));

	// call the inference function
    PyObject* pArgs = PyTuple_New(1);
    PyTuple_SetItem(pArgs, 0, pObservation);
    PyObject* pValue = PyObject_CallObject(pInferenceFunc, pArgs);
    Py_DECREF(pArgs);
    
    if (pValue == nullptr) {
        PyErr_Print();
        std::cerr << "ERROR: inference failed!" << std::endl;
        return action;
    }
    
    // parse tuple
    if (PyTuple_Check(pValue) && PyTuple_Size(pValue) == 3) {
        action.driveInput = (int)PyLong_AsLong(PyTuple_GetItem(pValue, 0));
        action.steerInput = (int)PyLong_AsLong(PyTuple_GetItem(pValue, 1));
        action.boostActive = (int)PyLong_AsLong(PyTuple_GetItem(pValue, 2));
    } else {
        std::cerr << "ERROR: Expected tuple of (drive, steer, boost)" << std::endl;
    }
    
    Py_DECREF(pValue);
    return action;
}

std::vector<float> Agent::GetObservationVector(ArenaProperties& arenaProps, Car& player, Ball& ball) {
    AgentObservation obs{};

    // self
    obs.SELF_side = 1; // hard code to right side

    b2Vec2 SELF_pos = car.Position();
    b2Vec2 ownGoal = b2Vec2{arenaProps.position.x + arenaProps.size.x / 2, arenaProps.position.y} - SELF_pos;
    b2Vec2 targetGoal = b2Vec2{arenaProps.position.x - arenaProps.size.x / 2, arenaProps.position.y} - SELF_pos;
    obs.SELF_ownGoalX = ownGoal.x;
    obs.SELF_ownGoalY = ownGoal.x;
    obs.SELF_targetGoalX = targetGoal.x;
    obs.SELF_targetGoalY = targetGoal.x;

    obs.SELF_posX = SELF_pos.x;
    obs.SELF_posY = SELF_pos.y;

    b2Vec2 SELF_vel = car.Velocity(); 
    obs.SELF_velX = SELF_vel.x;
    obs.SELF_velY = SELF_vel.y;

    obs.SELF_ang = car.Angle();
    obs.SELF_angVel = car.AngularVelocity();
    obs.SELF_boostRatio = car.CurrentBoostRatio();

    obs.SELF_driveInput = car.GetDriveInput();
    obs.SELF_steerInput = car.GetSteerInput();
    obs.SELF_isBoosting = car.IsBoosting();

    // opponent
    b2Vec2 OPP_pos = player.Position() - SELF_pos;
    b2Vec2 OPP_vel = player.Velocity();
    obs.OPP_posX = OPP_pos.x;
    obs.OPP_posY = OPP_pos.y;
    obs.OPP_velX = OPP_vel.x;
    obs.OPP_velY = OPP_vel.y;

    obs.OPP_ang = player.Angle();
    obs.OPP_angVel = player.AngularVelocity();

    // ball
    b2Vec2 BALL_pos = ball.Position() - SELF_pos;
    b2Vec2 BALL_vel = ball.Velocity();
    obs.BALL_posX = BALL_pos.x;
    obs.BALL_posY = BALL_pos.y;
    obs.BALL_velX = BALL_vel.x;
    obs.BALL_velY = BALL_vel.y;

    return {
        (float)obs.SELF_side,
        obs.SELF_ownGoalX,
        obs.SELF_ownGoalY,
        obs.SELF_targetGoalX,
        obs.SELF_targetGoalY,
        obs.SELF_posX,
        obs.SELF_posY,
        obs.SELF_velX,
        obs.SELF_velY,
        obs.SELF_ang,
        obs.SELF_angVel,
        obs.SELF_boostRatio,
        obs.SELF_driveInput,
        obs.SELF_steerInput,
        (float)obs.SELF_isBoosting,
        obs.OPP_posX,
        obs.OPP_posY,
        obs.OPP_velX,
        obs.OPP_velY,
        obs.OPP_ang,
        obs.OPP_angVel,
        obs.BALL_posX,
        obs.BALL_posY,
        obs.BALL_velX,
        obs.BALL_velY
    };
}

void Agent::Update(ArenaProperties& arenaProps, Car& player, Ball& ball) {
    // get action
    auto action = GetAction(GetObservationVector(arenaProps, player, ball));

	// apply action
	car.SetDriving(action.driveInput);
	car.SetSteering(action.steerInput);
	car.SetBoost(action.boostActive);
}
