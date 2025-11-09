#pragma once
#include "core/entity/car.hpp"
#include <memory>
#include <vector>

class GameScene; // forward declare

class Agent {
public:
    struct Action {
        float drive;
        float steer;
        bool boost;
    };

    // State representation for neural network
    struct State {
        // Car state
        float posX, posY;
        float velX, velY;
        float angle;
        float angularVel;
        float boost;
        
        // Ball state
        float ballPosX, ballPosY;
        float ballVelX, ballVelY;
        
        // Relative to ball
        float distToBall;
        float angleToBall;
        
        std::vector<float> ToVector() const {
            return {posX, posY, velX, velY, angle, angularVel, boost,
                    ballPosX, ballPosY, ballVelX, ballVelY,
                    distToBall, angleToBall};
        }
    };

    // Experience for training
    struct Experience {
        State state;
        int actionIndex;
        float reward;
        State nextState;
        bool done;
        float logProb;
        float value;
    };

    bool ConnectToInferenceServer(const std::string& host, int port);
    void SetParentScene(GameScene* scene) { parentScene = scene; }
    int agentID = 1;  // 0 or 1 depending on which car this is

    Agent(Car& controlledCar);
    ~Agent();

    // Basic API
    int NumActions() const;
    void SetActionByIndex(int actionIndex);
    void SetActionRepeat(int steps);
    void SetRandomSeed(uint32_t seed);
    
    // Episode management
    void OnEpisodeBegin();
    void OnEpisodeEnd();
    void Reset();
    void Update(float deltaTime);
    
    // Current action info
    Action CurrentAction() const;
    int CurrentActionIndex() const;
    
    // Action encoding/decoding
    Action DecodeActionIndex(int actionIndex) const;
    int EncodeAction(const Action& a) const;
    
    // NEW: Neural network integration
    void SetNeuralNetworkMode(bool enabled);
    bool IsNeuralNetworkMode() const { return useNeuralNetwork; }
    
    // State observation
    State GetCurrentState(const b2Vec2& ballPos, const b2Vec2& ballVel) const;
    
    // Experience collection
    void StoreExperience(const State& state, int action, float reward, 
                        const State& nextState, bool done, 
                        float logProb, float value);
    const std::vector<Experience>& GetExperiences() const { return experienceBuffer; }
    void ClearExperiences() { experienceBuffer.clear(); }
    
    // Reward calculation
    float CalculateReward(const State& prevState, const State& currentState, 
                         bool scored, bool conceded) const;
    
    // For neural network to set action with log prob and value
    void SetActionWithMetadata(int actionIndex, float logProb, float value);
    
private:
    Car& car;
    int actionRepeatSteps;
    int stepsUntilResample;
    Action currentAction;
    int currentActionIndex;
    
    // Neural network mode
    bool useNeuralNetwork;
    std::vector<Experience> experienceBuffer;
    float currentLogProb;
    float currentValue;

    bool useInference;
    int sockfd;
    GameScene* parentScene;
    
    // RNG for random agent
    struct RNGState;
    std::unique_ptr<RNGState> rng;
    
    void ApplyAction(const Action& action);
    int SampleRandomActionIndex();
};