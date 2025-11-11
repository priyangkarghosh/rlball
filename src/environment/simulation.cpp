#include "environment/simulation.hpp"

static constexpr int TRUNCATION_TIME = 30; // seconds
static constexpr int MAX_EPISODE_TIME = 300; // seconds

// simulaiton environment for the agent
Simulation::Simulation(
    float step
) : step(step), 
    rng(std::random_device{}()) 
{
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

    // generate spawning zones
    GenerateZones();
    
    // set up agents
    carProps = CarProperties{};
}

void Simulation::GenerateZones(float safetyMargin) {
    b2Vec2 arenaMin = arenaProps.position - 0.5f * arenaProps.size;
    b2Vec2 arenaMax = arenaProps.position + 0.5f * arenaProps.size;

    float halfWidth  = arenaProps.size.x / 2.0f;
    float halfHeight = arenaProps.size.y / 2.0f;
    float thirdHeight = arenaProps.size.y / 3.0f;

    float margin = safetyMargin;
    float cornerMargin = safetyMargin * 2;
    auto ClampZone = [&](b2Vec2 min, b2Vec2 max, bool corner = false) -> Zone {
        float appliedMargin = corner ? cornerMargin : margin;
        min.x += appliedMargin; min.y += appliedMargin;
        max.x -= appliedMargin; max.y -= appliedMargin;
        if (min.x > max.x) min.x = max.x - 0.01f;
        if (min.y > max.y) min.y = max.y - 0.01f;
        return {min, max};
    };

    zones.clear();

    // corner zones
    zones.push_back(ClampZone(b2Vec2({arenaMin.x, arenaMin.y + 2*thirdHeight}),
                              b2Vec2({arenaMin.x + halfWidth, arenaMax.y}), true));
    zones.push_back(ClampZone(b2Vec2({arenaMin.x + halfWidth, arenaMin.y + 2*thirdHeight}),
                              b2Vec2({arenaMax.x, arenaMax.y}), true));
    zones.push_back(ClampZone(b2Vec2({arenaMin.x, arenaMin.y}),
                              b2Vec2({arenaMin.x + halfWidth, arenaMin.y + thirdHeight}), true));
    zones.push_back(ClampZone(b2Vec2({arenaMin.x + halfWidth, arenaMin.y}),
                              b2Vec2({arenaMax.x, arenaMin.y + thirdHeight}), true));

    // center zones
    zones.push_back(ClampZone(b2Vec2({arenaMin.x, arenaMin.y + thirdHeight}),
                              b2Vec2({arenaMin.x + halfWidth, arenaMin.y + 2*thirdHeight})));
    zones.push_back(ClampZone(b2Vec2({arenaMin.x + halfWidth, arenaMin.y + thirdHeight}),
                              b2Vec2({arenaMax.x, arenaMin.y + 2*thirdHeight})));
}

void Simulation::Reset() {
    // reset state variables
    scorer = NONE;
    currentTime = 0.0;

    previousBallContactEntity = -1;
    previousBallContactTime = 0.0;
    
    // helper lambdas
    auto randRange = [&](float min, float max) {
        return min + unitDist(rng) * (max - min);
    };

    auto randomZonePosition = [&](const Zone& zone) -> b2Vec2 {
        return b2Vec2{
            randRange(zone.min.x, zone.max.x), 
            randRange(zone.min.y, zone.max.y)
        };
    };
    
    auto randomVelocity = [&]() -> b2Vec2 {
        return b2Vec2{
            randRange(-carProps.maxSpeed, carProps.maxSpeed), 
            randRange(-carProps.maxSpeed, carProps.maxSpeed)
        };
    };
    
    auto randomAngle = [&]() -> float {
        return randRange(0, 2 * B2_PI);
    };

    // shuffle zones
    std::shuffle(zones.begin(), zones.end(), rng);

    // spawn entities
    agentA = std::make_unique<Car>(
        *world, carProps, 
        randomZonePosition(zones[0]), 
        randomAngle(), true
    );
    
    agentB = std::make_unique<Car>(
        *world, carProps, 
        randomZonePosition(zones[1]), 
        randomAngle(), true
    );
    
    ball = std::make_unique<Ball>(
        *world, randomZonePosition(zones[2]), 
        world->PixelsToMeters(20.0f), true
    );
    
    // apply random impulse to ball
    b2Body_ApplyLinearImpulseToCenter(ball->GetBodyId(), randomVelocity(), true);
    
    // 0 time step to re-init bodies
    b2World_Step(world->GetWorldId(), 0.0f, 1);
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
    stepPacket.truncated = (
        (currentTime - previousBallContactTime) >= TRUNCATION_TIME ||
        currentTime >= MAX_EPISODE_TIME
    );

    // update observations
    stepPacket.observations.push_back(GetObservation(LEFT, *agentA, *agentB));
    stepPacket.observations.push_back(GetObservation(RIGHT, *agentB, *agentA));

    // update rewards
    stepPacket.rewards.push_back(CalculateReward(LEFT, *agentA));
    stepPacket.rewards.push_back(CalculateReward(RIGHT, *agentB));
    return stepPacket;
}

float Simulation::CalculateReward(const Side side, const Car& car) const {
    // Sparse reward: goal scoring
    if (scorer != NONE) return (scorer == side) ? 100.0f : -100.0f;
    
    float reward = 0.0f;
    
    float targetX = (side == LEFT) ? 
        arenaProps.position.x + arenaProps.size.x / 2 : 
        arenaProps.position.x - arenaProps.size.x / 2;
    float ballToGoalDir = (side == LEFT) ? 1.0f : -1.0f;
    
    b2Vec2 carPos = car.Position();
    b2Vec2 ballPos = ball->Position();
    b2Vec2 ballVel = ball->Velocity();
    float distToBall = b2Length(b2Sub(ballPos, carPos));
    float maxDist = arenaProps.size.x / 2;
    
    // Dense reward 1: Ball touch with directional analysis
    if (previousBallContactEntity == car.GetEntityId() && 
        (currentTime - previousBallContactTime) <= step * 3
    ) {
        float ballSpeed = b2Length(ballVel);
        float minPostTouchSpeed = 2.0f;  // speed threshold for rewarding touches
        
        if (ballSpeed >= minPostTouchSpeed) {
            float velTowardGoal = ballVel.x * ballToGoalDir;

            if (velTowardGoal > 0) {
                reward += 2.0f + std::clamp(velTowardGoal * 0.2f, 0.0f, 3.0f);  // 2 to 5
            } else {
                reward += std::clamp(velTowardGoal * 0.2f, -3.0f, 0.0f);  // -3 to 0
            }

            b2Vec2 carToBall = b2Normalize(b2Sub(ballPos, carPos));
            b2Vec2 frontDirection = b2Body_GetWorldVector(car.GetBodyId(), {0, 1});
            float frontAlignment = std::max(0.0f, b2Dot(frontDirection, carToBall));
            reward += frontAlignment * 1.0f;  // 0 to 1
        }
    }
    
    // Dense reward 2: Ball velocity toward goal
    float velTowardGoal = ballVel.x * ballToGoalDir;
    reward += std::clamp(velTowardGoal * 0.1f, -1.0f, 1.0f);  // -1 to 1
    
    // Dense reward 3: Ball distance to goal
    float ballDistToGoal = std::abs(ballPos.x - targetX);
    float normalizedDistToGoal = 1.0f - std::clamp(ballDistToGoal / arenaProps.size.x, 0.0f, 1.0f);
    reward += (normalizedDistToGoal - 0.5f) * 4.0f;  // -2 to 2
    
    // Dense reward 4: Moving toward ball
    b2Vec2 carVel = b2Body_GetLinearVelocity(car.GetBodyId());
    b2Vec2 carToBall = b2Sub(ballPos, carPos);
    
    if (distToBall > maxDist * 0.1f) {
        b2Vec2 carToBallNorm = b2Normalize(carToBall);
        float velocityTowardBall = b2Dot(carVel, carToBallNorm);
        reward += std::clamp(velocityTowardBall * 0.2f, -1.0f, 1.0f);  // -1 to 1
    }
    
    // Dense reward 5: Distance penalty
    float normalizedDist = std::clamp(distToBall / maxDist, 0.0f, 1.0f);
    reward += (0.5f - normalizedDist) * 4.0f;  // -2 to 2

    // Dense reward 6: Ball activity penalty (punish slow/stuck ball)
    float ballSpeed = b2Length(ballVel);
    float minDesiredSpeed = 1.5f;  // tune this
    if (ballSpeed < minDesiredSpeed) {
        reward -= (minDesiredSpeed - ballSpeed) * 3.0f;  // scales with how stuck it is
    }

    return reward;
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

    // draw the zones
    // for (size_t i = 0; i < zones.size(); i++) {
    //     const Zone& z = zones[i];
    //     b2Vec2 topLeft = world->MetersToPixels(z.min);
    //     b2Vec2 bottomRight = world->MetersToPixels(z.max);

    //     DrawRectangle(
    //         topLeft.x, topLeft.y, 
    //         bottomRight.x - topLeft.x, 
    //         bottomRight.y - topLeft.y, 
    //         ColorAlpha(PURPLE, 0.3f)
    //     );
    // }

    // draw the boosts
    auto drawBoost = [](float percentage, int y, Color color) {
        DrawText("Boost:", 10, y, 20, WHITE);
        DrawRectangle(75, y, percentage * 2, 20, color);
        DrawRectangleLines(75, y, 200, 20, WHITE);
    };
    
    // draw entities
    agentA->Draw(renderStyle, 0);
    drawBoost(agentA->CurrentBoostPercentage(), 60, renderStyle.teamAColour);

    agentB->Draw(renderStyle, 1);
    drawBoost(agentB->CurrentBoostPercentage(), 90, renderStyle.teamBColour);

    ball->Draw(renderStyle);

    // draw timer
    char timeText[16];
    sprintf(timeText, "%02d:%02d", int(currentTime) / 60, int(currentTime) % 60);
    DrawText(timeText, 10, 20, 24, RAYWHITE);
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