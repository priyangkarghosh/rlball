#include "environment/simulation.hpp"
#include <algorithm>

static constexpr int TRUNCATION_TIME = 30; // seconds
static constexpr int MAX_EPISODE_TIME = 150.0f; // seconds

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

    // calculate previous distances
    previousDistToBallA = b2Length(agentA->Position() - ball->Position());
    previousDistToBallB = b2Length(agentB->Position() - ball->Position());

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

// TRAINING REWARD INITIAL
// float Simulation::CalculateReward(const Side side, const Car& car) const { 
//     // sparse --> goal scoring
//     if (scorer != NONE) return (scorer == side) ? 100.0f : -100.0f;
    
//     float reward = 0.0f;
    
//     float targetX = (side == LEFT) ? 
//         arenaProps.position.x + arenaProps.size.x / 2 : 
//         arenaProps.position.x - arenaProps.size.x / 2;
//     float ballToGoalDir = (side == LEFT) ? 1.0f : -1.0f;
    
//     b2Vec2 carPos = car.Position();
//     b2Vec2 ballPos = ball->Position();
//     b2Vec2 ballVel = ball->Velocity();
//     float distToBall = b2Length(b2Sub(ballPos, carPos));
//     float prevDist = (side == LEFT) ? previousDistToBallA : previousDistToBallB;
//     float maxDist = arenaProps.size.x / 2;
    
//     // dense 1 --> ball touch
//     if (previousBallContactEntity == car.GetEntityId() && 
//         (currentTime - previousBallContactTime) <= step * 1.5f
//     ) {
//         float ballSpeed = b2Length(ballVel);
//         float velTowardGoal = ballVel.x * ballToGoalDir;
        
//         // base touch reward
//         reward += 6.0f;
        
//         // Reward hitting toward goal
//         if (velTowardGoal > 0)
//             reward += std::min(velTowardGoal * 0.5f, 3.0f);
        
//         // reward hard hits
//         reward += std::min(ballSpeed * 0.5f, 6.0f);
//         // penalize killing ball momentum
//         if (ballSpeed < 0.4f) reward -= 3.0f;
        
//         // bonus for hitting with front of car
//         b2Vec2 carToBall = b2Normalize(b2Sub(ballPos, carPos));
//         b2Vec2 frontDirection = b2Body_GetWorldVector(car.GetBodyId(), {0, 1});
//         float frontAlignment = std::max(0.0f, b2Dot(frontDirection, carToBall));
//         reward += frontAlignment * 3.0f;
//     }
    
//     // dense 2 --> positioning (TUNED DOWN)
//     float normalizedDist = std::clamp(distToBall / maxDist, 0.0f, 1.0f);
    
//     // 1. Velocity toward ball (reduced from 2.0f max to ~0.5f max)
//     b2Vec2 carToBall = b2Sub(ballPos, carPos);
//     b2Vec2 carToBallNorm = b2Normalize(carToBall);
//     float velocityTowardBall = std::max(0.0f, b2Dot(car.Velocity(), carToBallNorm));
//     float progressWeight = 0.5f + 0.5f * normalizedDist;
//     reward += velocityTowardBall * progressWeight * 1.0f;  // reduced from 2.0f
    
//     // 2. Distance progress reward (reduced from 15.0f to 5.0f)
//     float progress = prevDist - distToBall;
//     reward += progress * 7.0f;  // reduced from 15.0f
    
//     // 3. Distance-based baseline shaping (kept small)
//     reward -= normalizedDist * 0.2f;         // slightly reduced
//     reward += (1.0f - normalizedDist) * 0.2f;
//     return reward;
// }

// TRAINING #2 --> STRATEGY!!!
float Simulation::CalculateReward(const Side side, const Car& car) const {
    // sparse --> goal scoring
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
    float prevDist = (side == LEFT) ? previousDistToBallA : previousDistToBallB;
    float maxDist = arenaProps.size.x / 2;
    
    // Determine role based on position relative to ball
    float ballXProgress = (ballPos.x - arenaProps.position.x) * ballToGoalDir;
    float carXProgress = (carPos.x - arenaProps.position.x) * ballToGoalDir;
    bool isBallInOffensiveHalf = ballXProgress > 0;
    bool isCarBehindBall = carXProgress < ballXProgress;
    
    // dense 1 --> ball touch (context-aware)
    if (previousBallContactEntity == car.GetEntityId() && 
        (currentTime - previousBallContactTime) <= step * 1.5f
    ) {
        float ballSpeed = b2Length(ballVel);
        float velTowardGoal = ballVel.x * ballToGoalDir;
        
        // base touch reward
        reward += 6.0f;
        
        // Reward hitting toward goal (offensive play)
        if (velTowardGoal > 0) {
            reward += std::min(velTowardGoal * 0.5f, 3.0f);
            reward += std::min(ballSpeed * 0.5f, 6.0f);  // reward hard offensive hits
        }
        
        // Reward defensive clears (hitting away from own goal)
        if (velTowardGoal < 0 && !isBallInOffensiveHalf) {
            reward += 4.0f;  // defensive clear bonus
            reward += std::min(ballSpeed * 0.3f, 3.0f);
        }
        
        // penalize killing ball momentum
        if (ballSpeed < 0.4f) reward -= 3.0f;
        
        // bonus for hitting with front of car
        b2Vec2 carToBall = b2Normalize(b2Sub(ballPos, carPos));
        b2Vec2 frontDirection = b2Body_GetWorldVector(car.GetBodyId(), {0, 1});
        float frontAlignment = std::max(0.0f, b2Dot(frontDirection, carToBall));
        reward += frontAlignment * 3.0f;
    }
    
    // dense 2 --> strategic positioning
    float normalizedDist = std::clamp(distToBall / maxDist, 0.0f, 1.0f);
    
    // Ball threat assessment
    float ballThreat = 0.0f;
    if (ballVel.x * -ballToGoalDir > 0) {  // ball moving toward own goal
        ballThreat = std::min(std::abs(ballVel.x) / 10.0f, 1.0f);
    }
    
    // Defensive positioning: stay between ball and goal when ball is threatening
    if (ballThreat > 0.3f || (!isBallInOffensiveHalf && isCarBehindBall)) {
        float ownGoalX = (side == LEFT) ? 
            arenaProps.position.x - arenaProps.size.x / 2 : 
            arenaProps.position.x + arenaProps.size.x / 2;
        
        // Reward being between ball and goal
        float ballToGoalDist = std::abs(ballPos.x - ownGoalX);
        float carToGoalDist = std::abs(carPos.x - ownGoalX);
        float carToBallDist = std::abs(carPos.x - ballPos.x);
        
        if (carToGoalDist < ballToGoalDist) {  // car is between ball and goal
            reward += 1.5f * (1.0f + ballThreat);  // higher reward when threat is high
        }
        
        // Small penalty for being too far from defensive position
        if (distToBall > maxDist * 0.7f) {
            reward -= 0.5f;
        }
    }
    // Offensive positioning: be aggressive when ball is safe
    else if (isBallInOffensiveHalf || ballThreat < 0.2f) {
        // Velocity toward ball (offensive aggression)
        b2Vec2 carToBall = b2Sub(ballPos, carPos);
        b2Vec2 carToBallNorm = b2Normalize(carToBall);
        float velocityTowardBall = std::max(0.0f, b2Dot(car.Velocity(), carToBallNorm));
        float progressWeight = 0.5f + 0.5f * normalizedDist;
        reward += velocityTowardBall * progressWeight * 1.2f;
        
        // Distance progress reward
        float progress = prevDist - distToBall;
        reward += progress * 7.0f;
        
        // Reward being close to ball in offensive half
        reward += (1.0f - normalizedDist) * 0.3f;
    }
    
    // Penalize sitting still / encourage movement
    float carSpeed = b2Length(car.Velocity());
    if (carSpeed < 0.5f && distToBall > 2.0f) {
        reward -= 0.5f;  // small penalty for being idle far from ball
    }
    
    // Small penalty for overcommitting (both too far forward when ball is back)
    if (isBallInOffensiveHalf && carXProgress > ballXProgress + maxDist * 0.3f) {
        reward -= 0.3f;  // slightly out of position
    }
    
    // dense 3 --> subtle center bias (strategic field control)
    float ballCenteredness = 1.0f - std::abs(ballPos.x - arenaProps.position.x) / (arenaProps.size.x / 2);
    reward += ballCenteredness * 0.15f;  // +0 to +0.15 based on how centered ball is
    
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