#pragma once
#include "box2d/box2d.h"
#include "core/scene/scene.hpp"
#include "core/physics/world.hpp"
#include "core/physics/arena.hpp"
#include "core/entity/car.hpp"
#include "core/entity/ball.hpp"
#include "core/agent/agent.hpp"
#include "core/entity/render_style.hpp"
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

public:
    GameScene() {};
    ~GameScene() {};
   
    void Load();
    void Update(float deltaTime);
    void FixedUpdate(float fixedDeltaTime);
    void Draw();
};