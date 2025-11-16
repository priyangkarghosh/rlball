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
#include "core/scene/result_scene.hpp"
#include <memory>

class GameScene : public Scene {
private:
    RenderStyle renderStyle;
    CarProperties carProps;
    std::unique_ptr<Car> playerCar;
    std::unique_ptr<Car> agentCar;
    std::unique_ptr<Ball> ball;
    ArenaProperties arenaProps;
    std::unique_ptr<Arena> arena;
    std::unique_ptr<Button> pauseButton;
    std::unique_ptr<Button> backButton;

    // move this to the bottom
    std::unique_ptr<World> world;

    b2Vec2 arenaPosPixels;
    b2Vec2 arenaSizePixels;
    float goalWidthPixels;
    float goalDepthPixels;

    int leftScore  = 0;
    int rightScore = 0;
    int timer = 120;
    float timeAccumulator = 0;
    bool pause = false;

    void DrawUI();

public:
    GameScene() {};
    ~GameScene() {};

    std::unique_ptr<Agent> agentA;
    std::unique_ptr<Agent> agentB;
    bool headlessMode = false;

    void Load() override;  // Calls Load(false)
    void Load(bool headless);  // The actual implementation
    void Unload() override;
    void Update(float deltaTime);
    void FixedUpdate(float fixedDeltaTime);
    void Draw();
    void ResetEpisode();

    struct Observation {
        float agent_x, agent_y;
        float ball_x, ball_y;
        float player_x, player_y;
    };

    Observation GetObservation(int agent_id) const;
    float ComputeReward(int agent_id) const;
    int GetTimer() const { return timer; }
    void ResetPositions();
    const char* Name() const { return "GameScene"; }
    Car* GetPlayerCar() const { return playerCar.get(); }
    Car* GetAgentCar()  const { return agentCar.get();  }
    World* GetWorld()   const { return world.get();     }
};
