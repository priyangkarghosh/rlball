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
    iteration = 0;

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
        world->PixelsToMeters(25.0f), true
    );
    
    // apply random impulse to ball
    b2Body_ApplyLinearImpulseToCenter(ball->GetBodyId(), randomVelocity(), true);
    
    // 0 time step to re-init bodies
    b2World_Step(world->GetWorldId(), 0.0f, 1);
}

std::optional<Packets::Step> Simulation::Step(const AgentAction& a, const AgentAction& b) {
    if (!agentA || !agentB) return std::nullopt;

    // update current iteration
    iteration++;

    // update some stats
    previousDistToBallA = b2Length(agentA->Position() - ball->Position());
    if (agentA->CurrentBoostRatio() > 0.1) previousSufficientBoostTimeA = currentTime;

    previousDistToBallB = b2Length(agentB->Position() - ball->Position());
    if (agentB->CurrentBoostRatio() > 0.1) previousSufficientBoostTimeB = currentTime;

    previousBallSpeed = ball->Speed();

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
float Simulation::CalculateReward(const Side side, const Car& car) const { 
    float reward = 0.0f;

    // sparse --> goal scoring
    if (scorer != NONE) {
        if (scorer == side) { // we scored
            reward = 200.0f;

            // reward for scoring when the ball is going fast
            if (ball->Speed() > carProps.maxSpeed * 1.2f) reward += 20.0f;
        } else {
            // punish for being scored on and own goaling
            reward -= previousBallContactEntity == car.GetEntityId() ? 300 : 200;

            // punish for being far from the ball when scored on
            float distToBall = b2Length(b2Sub(ball->Position(), car.Position()));
            float maxDist = arenaProps.size.x / 2;
            float distancePenalty = (distToBall / maxDist) * 20.0f;  // up to -20
            reward -= distancePenalty;

            // punish for being scored on with a slow ball
            if (ball->Speed() < carProps.maxSpeed * 0.4f) reward -= 10.0f;
        }

        return reward;
    }

    // this is another end point
    // -> negative rewards for ending on a tie
    else if (currentTime >= MAX_EPISODE_TIME) {
        return -65.0f;
    }
    
    // DENSE REWARDS
    static const int DECAY_CONSTANT = 10000000;
    float decayFactor = std::exp(-iteration / DECAY_CONSTANT);
    float growthFactor = 1.0f - decayFactor;

    // 1 --> ball touch
    if (previousBallContactEntity == car.GetEntityId() && 
        (currentTime - previousBallContactTime) <= step * 1.2f
    ) {
        // base touch reward
        reward += 6.0f;
        
        // reward for change of ball velocity
        float ballSpeed = ball->Speed();
        float deltaSpeed = ballSpeed - previousBallSpeed;
        reward += std::min(abs(deltaSpeed) / 5.0f,  1.0f) * 5.0f * (1 + growthFactor * 0.6f);
        
        // bonus for hitting with front of car
        b2Vec2 carToBall = b2Normalize(b2Sub(ball->Position(), car.Position()));
        b2Vec2 frontDirection = b2Body_GetWorldVector(car.GetBodyId(), {0, 1});
        float frontAlignment = std::max(0.0f, b2Dot(frontDirection, carToBall));
        reward += frontAlignment * 1.5f;
    }

    // 2 --> boosting
    float boostRatio = car.CurrentBoostRatio();
    float boostReward = 0.0f;
    if (boostRatio <= 0.05f) boostReward -= 3.0f;
    else boostReward += sqrt(boostRatio) * 10.0f;
    if (car.GetBoostInput()) {
        if (boostRatio <= 0.1f) boostReward -= 6.0f;
        else if (boostRatio <= 0.2f) boostReward -= 3.0f;

        b2Vec2 carToBall = b2Normalize(b2Sub(ball->Position(), car.Position()));
        b2Vec2 frontDirection = b2Body_GetWorldVector(car.GetBodyId(), {0, 1});
        float frontAlignment = std::max(0.0f, b2Dot(frontDirection, carToBall));

        // reward boosting toward ball
        if (frontAlignment > 0.7f && car.GetDriveInput() == 1) boostReward += car.IsBoosting() ? 3.0f : 1.0f;
        else boostReward -= (car.GetDriveInput() == -1) ? 6.0f : (boostRatio <= 0.20f ? 4.0 : 0.0);
    }

    reward += boostReward;

    // DECAYING DENSE REWARDS
    // 3 --> start with rewarding velocity towards the ball
    //       slowly decay as they learn
    b2Vec2 carToBall = b2Normalize(b2Sub(ball->Position(), car.Position()));
    b2Vec2 carVelocity = b2Normalize(car.Velocity());
    float velocityAlignment = std::max(0.0f, b2Dot(carVelocity, carToBall));
    float velocityReward = velocityAlignment * 2.0f;
    reward += velocityReward;// * (1 + decayFactor);

    // // 4 --> start with rewarding being close to the ball
    // //       slowly decay as they learn
    float distToBall = b2Length(b2Sub(ball->Position(), car.Position()));
    float deltaDist = ((side == LEFT) ? previousDistToBallA : previousDistToBallB) - distToBall;
    float proximityReward = std::max(0.0f, deltaDist) * 2.0f;
    reward += proximityReward;// * (1 + decayFactor);

    // 5 --> reward the ball going fast
    //       slowly grow as the agent learns
    // float ballSpeed = ball->Speed();
    // b2Vec2 ballVelocity = b2Normalize(ball->Velocity());

    // // target direction
    // float ballX = ball->Position().x;
    // bool ballOnOurSide = (side == LEFT) ? (ballX < arenaProps.position.x) : (ballX > arenaProps.position.x);
    // b2Vec2 toOpponentGoal = (side == LEFT) ? b2Vec2{1.0f, 0.0f} : b2Vec2{-1.0f, 0.0f};

    // // calculate weights
    // float directionAlignment = std::max(0.0f, b2Dot(ballVelocity, toOpponentGoal));
    // float speedRatio = std::min(1.0f, ballSpeed / (carProps.maxSpeed * 1.5f));
    // float positionWeight = ballOnOurSide ? 1.0f : 1.5f;

    // // apply reward with growth factor
    // float speedReward = speedRatio * directionAlignment * positionWeight * 2.0f;
    // reward += speedReward;// * growthFactor;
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
    b2Vec2 OPP_pos = opp.Position() - SELF_pos;
    b2Vec2 OPP_vel = opp.Velocity();
    obs.OPP_posX = OPP_pos.x;
    obs.OPP_posY = OPP_pos.y;
    obs.OPP_velX = OPP_vel.x;
    obs.OPP_velY = OPP_vel.y;
    obs.OPP_ang = opp.Angle();
    obs.OPP_angVel = opp.AngularVelocity();

    // ball
    b2Vec2 BALL_pos = ball->Position() - SELF_pos;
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

        // check if this is a shot on goal
    }
    
    return true;
}