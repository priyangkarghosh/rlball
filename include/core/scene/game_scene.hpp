#pragma once
#include "box2d/box2d.h"
#include "core/scene/scene.hpp"
#include "core/scene/menu_scene.hpp"
#include "core/physics/world.hpp"
#include "core/physics/arena.hpp"
#include "core/entity/car.hpp"
#include "core/entity/ball.hpp"
#include "core/agent/agent.hpp"
#include "core/vfx/render_style.hpp"
#include <memory>

class GameScene : public Scene {
private:
    // physics world
    std::unique_ptr<World> world;
    RenderStyle renderStyle;

    // game objects
    CarProperties carProps;
    std::unique_ptr<Car> playerCar;
    std::unique_ptr<Car> agentCar;

    // agent controller
    std::unique_ptr<Agent> agent;

    // ball
    std::unique_ptr<Ball> ball;

    // arena
    ArenaProperties arenaProps;
    std::unique_ptr<Arena> arena;

    b2Vec2 arenaPosPixels;
    b2Vec2 arenaSizePixels;
    float goalWidthPixels;
    float goalDepthPixels;

    // game stats
    int leftScore =  0;
    int rightScore = 0;
    int timer = 10;
    float timeAccumulator = 0;

    void DrawUI();
    
    
public:
    GameScene() {};
    ~GameScene() {};
   
    void Load();
    void Update(float deltaTime);
    void FixedUpdate(float fixedDeltaTime);
    void Draw();

    struct Observation {
        float agent_x, agent_y;
        float ball_x, ball_y;
    };
    
    Observation GetObservation() const;
    float ComputeReward() const;
    Agent& GetAgent() const { return *agent; }
    int GetTimer() const { return timer; }
    void ResetPositions();
};