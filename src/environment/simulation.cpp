#include "environment/simulation.hpp"
#include <algorithm>

static constexpr int TRUNCATION_TIME = 30; // seconds
static constexpr int MAX_EPISODE_TIME = 30.0f; // seconds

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
    
    // update shot state
    shotAttempt.shooter = NONE;
    shotAttempt.activeShot = false;
    shotAttempt.possibleShot = false;
    shotAttempt.shotRewarded = false;
    shotAttempt.timestamp = 0.0f;

    // update save state
    saveAttempt.saver = NONE;
    saveAttempt.activeSave = false;
    saveAttempt.possibleSave = false;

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
    // std::shuffle(zones.begin(), zones.end(), rng);

    // // spawn entities
    // agentA = std::make_unique<Car>(
    //     *world, carProps, 
    //     randomZonePosition(zones[0]), 
    //     randomAngle(), true
    // );
    
    // agentB = std::make_unique<Car>(
    //     *world, carProps, 
    //     randomZonePosition(zones[1]), 
    //     randomAngle(), true
    // );
    
    // ball = std::make_unique<Ball>(
    //     *world, randomZonePosition(zones[2]), 
    //     world->PixelsToMeters(25.0f), true
    // );
    
    // // apply random impulse to ball
    // b2Body_ApplyLinearImpulseToCenter(ball->GetBodyId(), randomVelocity(), true);

    agentA = std::make_unique<Car>(
        *world, carProps, 
        world->PixelsToMeters(b2Vec2{240, 360}), 
        -90, true
    );
    
    agentB = std::make_unique<Car>(
        *world, carProps, 
        world->PixelsToMeters(b2Vec2{840, 360}), 
        90, true
    );
    
    ball = std::make_unique<Ball>(
        *world, world->PixelsToMeters(b2Vec2{640, 360}), 
        world->PixelsToMeters(25.0f), true
    );
    
    // 0 time step to re-init bodies
    b2World_Step(world->GetWorldId(), 0.0f, 1);
}

std::optional<Packets::Step> Simulation::Step(const AgentAction& a, const AgentAction& b) {
    if (!agentA || !agentB) return std::nullopt;

    // update current iteration
    iteration++;

    // reset the ball
    if (scorer != NONE) {
        ball = std::make_unique<Ball>(
            *world, world->PixelsToMeters(b2Vec2{640, 360}), 
            world->PixelsToMeters(25.0f), true
        );
    }

    // update some stats
    const b2Vec2 ballPos = ball->Position();

    // goal positions
    float leftGoalX = arenaProps.position.x - arenaProps.size.x / 2;
    float rightGoalX = arenaProps.position.x + arenaProps.size.x / 2;
    float goalYMin = arenaProps.position.y - arenaProps.goalWidth / 2;
    float goalYMax = arenaProps.position.y + arenaProps.goalWidth / 2;

    // Clamp ball Y position to goal width to find closest point on goal line
    float clampedY = std::clamp(ballPos.y, goalYMin, goalYMax);

    // Agent A distances
    previousDistToBallA = b2Length(b2Sub(agentA->Position(), ballPos));

    // For LEFT side agent (agentA attacks right goal, defends left goal)
    b2Vec2 closestPointRightGoal = {rightGoalX, clampedY};
    b2Vec2 closestPointLeftGoal = {leftGoalX, clampedY};
    previousBallToGoalDistA = b2Length(b2Sub(ballPos, closestPointRightGoal));
    previousBallToOwnGoalDistA = b2Length(b2Sub(ballPos, closestPointLeftGoal));

    // Agent B distances
    previousDistToBallB = b2Length(b2Sub(agentB->Position(), ballPos));

    // For RIGHT side agent (agentB attacks left goal, defends right goal)
    previousBallToGoalDistB = b2Length(b2Sub(ballPos, closestPointLeftGoal));
    previousBallToOwnGoalDistB = b2Length(b2Sub(ballPos, closestPointRightGoal));

    previousBallSpeed = ball->Speed();
    previousBallVelocity = ball->Velocity();

    shotOnLeftGoal = IsShotOnGoal(RIGHT);
    shotOnRightGoal = IsShotOnGoal(LEFT);

    // update agent inputs
    ApplyInput(a, *agentA);
    ApplyInput(b, *agentB);

    // update physics
    agentA->Update(step);
    agentB->Update(step);
    
    // step the physics world
    world->Tick(step);

    // update current time
    currentTime += step;

    // update shot state
    UpdateShotState();

    // scoring
    scorer = NONE;
    if (ballPos.y >= arenaProps.position.y - arenaProps.goalWidth / 2 && 
        ballPos.y <= arenaProps.position.y + arenaProps.goalWidth / 2
    ) {
        if (ballPos.x - ball->Radius() <= arenaProps.position.x - arenaProps.size.x / 2) scorer = RIGHT;
        else if (ballPos.x + ball->Radius() >= arenaProps.position.x + arenaProps.size.x / 2) scorer = LEFT;
    }

    // create return packet
    Packets::Step stepPacket{};
    stepPacket.numAgents = 2;
    stepPacket.terminated = scorer != NONE;
    //stepPacket.terminated = false;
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

float Simulation::CalculateReward(const Side side, const Car& car) { 
    float reward = 0.0f;
    
    // SPARSE --> goal scoring
    if (scorer != NONE) {
        if (scorer == side) {
            reward = 200.0f;
            if (ball->Speed() > carProps.maxSpeed * 1.2f) reward += 20.0f;
        } else {
            reward -= previousBallContactEntity == car.GetEntityId() ? 300 : 200;
            float distToBall = b2Length(b2Sub(ball->Position(), car.Position()));
            float maxDist = arenaProps.size.x / 2;
            float distancePenalty = (distToBall / maxDist) * 20.0f;
            reward -= distancePenalty;
            if (ball->Speed() < carProps.maxSpeed * 0.4f) reward -= 10.0f;
        }
        return reward;
    }

    else if (currentTime >= MAX_EPISODE_TIME) {
        reward = -125.0f;
    }
    
    // DENSE REWARDS
    static const int DECAY_CONSTANT = 10000000;
    float decayFactor = std::exp(-iteration / DECAY_CONSTANT);
    float growthFactor = 1.0f - decayFactor;
    
    // Goal line definitions
    float leftGoalX = arenaProps.position.x - arenaProps.size.x / 2;
    float rightGoalX = arenaProps.position.x + arenaProps.size.x / 2;
    float goalYMin = arenaProps.position.y - arenaProps.goalWidth / 2;
    float goalYMax = arenaProps.position.y + arenaProps.goalWidth / 2;
    
    b2Vec2 ballPos = ball->Position();
    float clampedY = std::clamp(ballPos.y, goalYMin, goalYMax);
    
    // Closest points on goal lines
    b2Vec2 opponentGoal = {side == LEFT ? rightGoalX : leftGoalX, clampedY};
    b2Vec2 ownGoal = {side == LEFT ? leftGoalX : rightGoalX, clampedY};
    
    // 1 --> ball touch
    if (previousBallContactEntity == car.GetEntityId() && 
        (currentTime - previousBallContactTime) <= step * 1.2f
    ) {
        reward += 10.0f;
        
        // reward for ball speed change
        float ballSpeed = ball->Speed();
        float deltaSpeed = ballSpeed - previousBallSpeed;
        reward += std::min(abs(deltaSpeed) / 5.0f, 1.0f) * 5.0f;
        
        // reward for hitting towards enemy net
        b2Vec2 ballVelocity = ball->Velocity();
        b2Vec2 deltaVelocity = b2Normalize(b2Sub(ballVelocity, previousBallVelocity));
        b2Vec2 ballToGoal = b2Normalize(b2Sub(opponentGoal, ballPos));
        float goalAlignment = std::max(0.0f, b2Dot(deltaVelocity, ballToGoal));
        reward += goalAlignment * 8.0f; // strong reward for goal-directed hits
        
        // bonus for hitting with front of car
        b2Vec2 carToBall = b2Normalize(b2Sub(ballPos, car.Position()));
        b2Vec2 frontDirection = b2Body_GetWorldVector(car.GetBodyId(), {0, 1});
        float frontAlignment = std::max(0.0f, b2Dot(frontDirection, carToBall));
        reward += frontAlignment * 1.5f;
    }
    
    // 2 --> boosting
    float boostRatio = car.CurrentBoostRatio();
    float boostReward = 0.0f;
    if (boostRatio <= 0.05f) boostReward -= 3.0f;
    else boostReward += sqrt(boostRatio) * 7.0f;
    
    if (car.GetBoostInput()) {
        if (boostRatio <= 0.1f) boostReward -= 4.0f;
        else if (boostRatio <= 0.2f) boostReward -= 2.0f;
        
        b2Vec2 carToBall = b2Normalize(b2Sub(ballPos, car.Position()));
        b2Vec2 frontDirection = b2Body_GetWorldVector(car.GetBodyId(), {0, 1});
        float frontAlignment = std::max(0.0f, b2Dot(frontDirection, carToBall));
        
        if (frontAlignment > 0.7f && car.GetDriveInput() == 1) {
            boostReward += car.IsBoosting() ? 3.0f : 1.0f;
        } else {
            boostReward -= (car.GetDriveInput() == -1) ? 6.0f : (boostRatio <= 0.20f ? 4.0 : 0.0);
        }
    }

    if (car.Speed() > 6.2f) boostReward += 4.0f;
    reward += boostReward;
    
    // 3 --> start with rewarding velocity towards the ball
    //       slowly decay as they learn
    b2Vec2 carToBall = b2Normalize(b2Sub(ball->Position(), car.Position()));
    b2Vec2 carVelocity = b2Normalize(car.Velocity());
    float velocityAlignment = std::max(0.0f, b2Dot(carVelocity, carToBall));
    float velocityReward = velocityAlignment * 3.0f;
    reward += velocityReward;// * (1 + decayFactor);

    // 4 --> start with rewarding being close to the ball
    //       slowly decay as they learn
    float distToBall = b2Length(b2Sub(ball->Position(), car.Position()));
    float deltaDist = ((side == LEFT) ? previousDistToBallA : previousDistToBallB) - distToBall;
    float proximityReward = std::max(0.0f, deltaDist) * 3.0f;
    reward += proximityReward;// * (1 + decayFactor);

    // 5 --> reward ball movement toward enemy goal
    float distBallToGoal = b2Length(b2Sub(opponentGoal, ballPos));
    float prevDistBallToGoal = (side == LEFT) ? previousBallToGoalDistA : previousBallToGoalDistB;
    float ballGoalProgress = prevDistBallToGoal - distBallToGoal;
    reward += ballGoalProgress * 3.0f;
    
    // 6 --> penalty for ball moving toward own goal (worse if far from ball)
    float distBallToOwnGoal = b2Length(b2Sub(ownGoal, ballPos));
    float prevDistBallToOwnGoal = (side == LEFT) ? previousBallToOwnGoalDistA : previousBallToOwnGoalDistB;
    float dangerProgress = prevDistBallToOwnGoal - distBallToOwnGoal;
    if (dangerProgress > 0) {
        float distToBall = b2Length(b2Sub(ballPos, car.Position()));
        float maxDist = arenaProps.size.x / 2;
        float distanceMultiplier = 1.0f + (distToBall / maxDist) * 2.0f; // ranges from 1.0x to 3.0x
        reward -= dangerProgress * 6.0f * distanceMultiplier;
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
        
        Side contacter = contactId == agentAId ? LEFT : RIGHT;
        Side opponent = contacter == LEFT ? RIGHT : LEFT;

        // update shot state
        if (!sim->shotAttempt.activeShot || sim->shotAttempt.shooter == contacter) {
            sim->shotAttempt.possibleShot = true;
            sim->shotAttempt.shooter = contacter;
        }

        // update save state
        // -> check if its currently on goal for the opponent
        // -> if it is, mark it as a potential save
        if (opponent == LEFT && sim->shotOnRightGoal || 
            opponent == RIGHT && sim->shotOnLeftGoal) {
            sim->saveAttempt.possibleSave = true;
            sim->saveAttempt.saver = contacter;
        }
    }
    
    return true;
}

void Simulation::UpdateShotState() {
    shotAttempt.activeShot = IsShotOnGoal(shotAttempt.shooter);
    if (shotAttempt.possibleShot && shotAttempt.activeShot) {
        shotAttempt.timestamp = currentTime;
        shotAttempt.shotRewarded = false;
    }

    shotAttempt.possibleShot = false;
}

void Simulation::UpdateSaveState() {
    if (!saveAttempt.possibleSave) return;

    Side opponent = saveAttempt.saver == LEFT ? RIGHT : LEFT;
    if (!IsShotOnGoal(opponent)) saveAttempt.activeSave = true;
    saveAttempt.possibleSave = false;
}

bool Simulation::IsShotOnGoal(Side shooter) {
    // make sure the ball is fast enough to be an attempted shot
    float speed = ball->Speed();
    if (speed < 1.0f) return false;
    
    b2Vec2 ballPos = ball->Position();
    b2Vec2 ballVel = ball->Velocity();
    
    // calculate goal boundaries
    float goalYMin = arenaProps.position.y - arenaProps.goalWidth / 2;
    float goalYMax = arenaProps.position.y + arenaProps.goalWidth / 2;
    float ballRadius = ball->Radius();
    
    // determine which goal to check
    float targetGoalX;
    float requiredVelSign;
    if (shooter == LEFT) {
        // left side shoots at right goal
        targetGoalX = arenaProps.position.x + arenaProps.size.x / 2;
        requiredVelSign = 1.0f; // must be moving right
    } else {
        // right side shoots at left goal
        targetGoalX = arenaProps.position.x - arenaProps.size.x / 2;
        requiredVelSign = -1.0f; // must be moving left
    }
    
    // check if ball is moving toward target goal
    if (ballVel.x * requiredVelSign <= 0) return false;
    
    // Box2D applies damping as: v(t) = v(0) * exp(-damping * t)
    // We need to solve for when the ball reaches the goal X position
    // Integrating: x(t) = x(0) + v(0)/damping * (1 - exp(-damping * t))
    
    const float damping = 0.2f; // linear damping from Ball constructor
    float distanceToGoal = targetGoalX - ballPos.x;
    
    // Solve for time: distanceToGoal = vx/damping * (1 - exp(-damping * t))
    // Rearranging: exp(-damping * t) = 1 - (distanceToGoal * damping / vx)
    float dampingRatio = (distanceToGoal * damping) / ballVel.x;
    
    // Check if ball can reach the goal (ratio must be < 1)
    if (dampingRatio >= 1.0f) return false;
    
    float timeToGoal = -std::log(1.0f - dampingRatio) / damping;
    if (timeToGoal <= 0) return false;
    
    // Project Y position using damped velocity
    // y(t) = y(0) + vy/damping * (1 - exp(-damping * t))
    float projectedY = ballPos.y + (ballVel.y / damping) * (1.0f - std::exp(-damping * timeToGoal));
    
    // check if projected position is within goal
    return (projectedY + ballRadius >= goalYMin && projectedY - ballRadius <= goalYMax);
}