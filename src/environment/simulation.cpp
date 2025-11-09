#include "environment/simulation.hpp"
#include <iostream>

// simulaiton environment for the agent
Simulation::Simulation(float step) : step(step) {
    // create the physics world
    world = std::make_unique<World>();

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

void Simulation::Step(const AgentInput& a, const AgentInput& b) {
    if (!agentA || !agentB) return;

    // scoring
    const b2Vec2 ballPos = ball->Position();

    // -> left goal
    if (ballPos.x - ball->Radius() <= arenaProps.position.x - arenaProps.size.x / 2 &&
        ballPos.y >= arenaProps.position.y - arenaProps.goalWidth / 2 &&
        ballPos.y <= arenaProps.position.y + arenaProps.goalWidth / 2) {
        // reset ball
        b2Body_SetTransform(ball->GetBodyId(), world->PixelsToMeters((b2Vec2){640.0f, 360.0f}), b2MakeRot(0));
        b2Body_SetLinearVelocity(ball->GetBodyId(), {0, 0});
        b2Body_SetAngularVelocity(ball->GetBodyId(), 0);
    }
    
    // -> right goal
    if (ballPos.x + ball->Radius()  >= arenaProps.position.x + arenaProps.size.x / 2 &&
        ballPos.y >= arenaProps.position.y - arenaProps.goalWidth / 2 &&
        ballPos.y <= arenaProps.position.y + arenaProps.goalWidth / 2) {
        // reset ball
        b2Body_SetTransform(ball->GetBodyId(), world->PixelsToMeters((b2Vec2){640.0f, 360.0f}), b2MakeRot(0));
        b2Body_SetLinearVelocity(ball->GetBodyId(), {0, 0});
        b2Body_SetAngularVelocity(ball->GetBodyId(), 0);
    }

    // update physics
    agentA->Update(step);
    agentB->Update(step);
    
    // step the physics world
    world->Tick(step);

    // update agent inputs
    ApplyInput(a, *agentA);
    ApplyInput(b, *agentB);
}

float Simulation::CalculateReward(const Side side, const Car& car) const {

}

void Simulation::GetObservations(PacketTypes::Observation& obsA, PacketTypes::Observation& obsB) {
    auto fillObservation = [this](const Side side, const Car& self, const Car& opp, const Ball& ball, PacketTypes::Observation& obs) {
        // ===== SELF =====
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

        // ===== OPPOSITION =====
        b2Vec2 OPP_pos = opp.Position();
        b2Vec2 OPP_vel = opp.Velocity();
        obs.OPP_posX = OPP_pos.x;
        obs.OPP_posY = OPP_pos.y;
        obs.OPP_velX = OPP_vel.x;
        obs.OPP_velY = OPP_vel.y;
        obs.OPP_ang = opp.Angle();
        obs.OPP_angVel = opp.AngularVelocity();

        // ===== BALL =====
        obs.BALL_posX = ball.Position().x;
        obs.BALL_posY = ball.Position().y;
        obs.BALL_velX = ball.Velocity().x;
        obs.BALL_velY = ball.Velocity().y;

        // ===== BALL =====
        obs.reward = CalculateReward(side, self);
    };

    fillObservation(LEFT, *agentA, *agentB, *ball, obsA);
    fillObservation(RIGHT, *agentB, *agentA, *ball, obsB);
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