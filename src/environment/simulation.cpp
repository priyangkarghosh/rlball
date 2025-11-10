#include "environment/simulation.hpp"
#include <iostream>
#include <optional>

static constexpr int TRUNCATION_TIME = 10; // seconds

// simulaiton environment for the agent
Simulation::Simulation(float step) : step(step) {
    // create the physics world
    world = std::make_unique<World>();

    // set up collision callback
    b2World_SetPreSolveCallback(world->GetWorldId(), PreSolveCallback, this);

    // setup arena
    arenaProps = {
        .position = world->PixelsToMeters(b2Vec2{640.0f, 360.0f}),
        .size = world->PixelsToMeters(b2Vec2{760.0f, 560.0f}),
        .cornerRadius = world->PixelsToMeters(120.0f),
        .bevelSegments = 8,
        .goalWidth = world->PixelsToMeters(160.0f),
        .goalDepth = world->PixelsToMeters(100.0f),
        .wallThickness = 0.2f
    };
    arena = std::make_unique<Arena>(*world, arenaProps);
    
    // set up agents
    carProps = CarProperties{};
    this->Reset();
}

void Simulation::Reset() {
    // reset state variables
    scorer = NONE;
    currentTime = 0.0;

    previousBallContactEntity = -1;
    previousBallContactTime = 0.0;

    // reset entities
    agentA = std::make_unique<Car>(
        *world, carProps, 
        world->PixelsToMeters(b2Vec2{400.0f, 300.0f}), 0
    );

    agentB = std::make_unique<Car>(
        *world, carProps, 
        world->PixelsToMeters(b2Vec2{600.0f, 300.0f}), 0
    );   

    ball = std::make_unique<Ball>(
        *world, world->PixelsToMeters(b2Vec2{640.0f, 360.0f}), 
        world->PixelsToMeters(20.0f)
    );
}

std::optional<Packets::Step> Simulation::Step(const AgentAction& a, const AgentAction& b) {
    if (!agentA || !agentB) return std::nullopt;

    // update agent inputs
    ApplyInput(a, *agentA);
    ApplyInput(b, *agentB);

    // update physics
    agentA->Update(step);
    agentB->Update(step);
    
    // step the physics world
    world->Tick(step);

    // scoring
    const b2Vec2 ballPos = ball->Position();
    if (ballPos.y >= arenaProps.position.y - arenaProps.goalWidth / 2 && 
        ballPos.y <= arenaProps.position.y + arenaProps.goalWidth / 2
    ) {
        if (ballPos.x - ball->Radius() <= arenaProps.position.x - arenaProps.size.x / 2) scorer = RIGHT;
        else if (ballPos.x + ball->Radius() >= arenaProps.position.x + arenaProps.size.x / 2) scorer = LEFT;
    }

    // update current time
    currentTime += step;

    // create return packet
    Packets::Step stepPacket{};
    stepPacket.numAgents = 2;
    stepPacket.terminated = scorer != NONE;
    stepPacket.truncated = (currentTime - previousBallContactTime) >= TRUNCATION_TIME;

    // update observations
    stepPacket.observations.push_back(GetObservation(LEFT, *agentA, *agentB));
    stepPacket.observations.push_back(GetObservation(RIGHT, *agentB, *agentA));

    // update rewards
    stepPacket.rewards.push_back(CalculateReward(LEFT, *agentA));
    stepPacket.rewards.push_back(CalculateReward(RIGHT, *agentB));
    return stepPacket;
}

float Simulation::CalculateReward(const Side side, const Car& car) const {
    if (scorer != NONE) return (scorer == side) ? 100 : -100;
    return 0.0f;
}

AgentObservation Simulation::GetObservation(const Side side, const Car& self, const Car& opp) const {
    AgentObservation obs{};

    // self
    obs.SELF_side = side;

    b2Vec2 SELF_pos = self.Position();
    obs.SELF_posX = SELF_pos.x;
    obs.SELF_posY = SELF_pos.y;

    b2Vec2 SELF_vel = self.Velocity(); 
    obs.SELF_velX = SELF_vel.x;
    obs.SELF_velY = SELF_vel.y;

    obs.SELF_ang = self.Angle();
    obs.SELF_angVel = self.AngularVelocity();
    obs.SELF_boostRatio = self.CurrentBoostRatio();

    obs.SELF_driveInput = self.GetDriveInput();
    obs.SELF_steerInput = self.GetSteerInput();
    obs.SELF_isBoosting = self.IsBoosting();

    // opponent
    b2Vec2 OPP_pos = opp.Position();
    b2Vec2 OPP_vel = opp.Velocity();
    obs.OPP_posX = OPP_pos.x;
    obs.OPP_posY = OPP_pos.y;
    obs.OPP_velX = OPP_vel.x;
    obs.OPP_velY = OPP_vel.y;
    obs.OPP_ang = opp.Angle();
    obs.OPP_angVel = opp.AngularVelocity();

    // ball
    b2Vec2 BALL_pos = ball->Position();
    b2Vec2 BALL_vel = ball->Velocity();
    obs.BALL_posX = BALL_pos.x;
    obs.BALL_posY = BALL_pos.y;
    obs.BALL_velX = BALL_vel.x;
    obs.BALL_velY = BALL_vel.y;
    return obs;
}

void Simulation::Draw() {
    ClearBackground(DARKGRAY);
    
    // draw the arena
    auto renderStyle = RenderStyle();
    arena->Draw(renderStyle, 0, 0);
    agentA->Draw(renderStyle, 0);
    agentB->Draw(renderStyle, 1);
    ball->Draw(renderStyle);   
}

// PHYSICS CALLBACKS
bool Simulation::PreSolveCallback(b2ShapeId shapeIdA, b2ShapeId shapeIdB, b2Manifold* manifold, void* context) {
    Simulation* sim = static_cast<Simulation*>(context);
 
    // get entities
    Entity* entityA = Entity::FromBody(b2Shape_GetBody(shapeIdA));
    Entity* entityB = Entity::FromBody(b2Shape_GetBody(shapeIdB));
    if (!entityA || !entityB) return true;
    
    int idA = entityA->GetEntityId();
    int idB = entityB->GetEntityId();

    int ballId = sim->ball->GetEntityId();
    int agentAId = sim->agentA->GetEntityId();
    int agentBId = sim->agentB->GetEntityId();
    
    // check if ball collided with either agent
    if ((idA == ballId && (idB == agentAId || idB == agentBId)) ||
        (idB == ballId && (idA == agentAId || idA == agentBId))) {
        
        int contactId = (idA == ballId) ? idB : idA;
        sim->previousBallContactEntity = contactId;
        sim->previousBallContactTime = sim->currentTime;
    }
    
    return true;
}