#include <random>
#include <algorithm>
#include "core/agent/agent.hpp"

struct Agent::RNGState {
	std::mt19937 engine;
	std::uniform_int_distribution<int> actionDist; // over discrete action indices

	RNGState()
		: engine(std::random_device{}()), actionDist(0, 17) {}
};

static inline float DiscreteToFloat(int v) {
	// maps {-1, 0, 1} to floats
	return static_cast<float>(v);
}

Agent::Agent(Car* controlledCar)
	: car(controlledCar),
	  actionRepeatSteps(10),
	  stepsUntilResample(0),
	  currentAction{0.0f, 0.0f, false},
	  currentActionIndex(4),
	  rng(new RNGState()) {}

int Agent::NumActions() const {
	return 18; // 3 (drive) * 3 (steer) * 2 (boost)
}

void Agent::SetActionByIndex(int actionIndex) {
	if (car == nullptr) return;
	actionIndex = std::clamp(actionIndex, 0, NumActions() - 1);
	currentActionIndex = actionIndex;
	currentAction = DecodeActionIndex(actionIndex);
	ApplyAction(currentAction);
}

void Agent::SetActionRepeat(int steps) {
	actionRepeatSteps = steps > 0 ? steps : 1;
}

void Agent::SetRandomSeed(uint32_t seed) {
	rng->engine.seed(seed);
}

void Agent::OnEpisodeBegin() {
	stepsUntilResample = 0;
	currentAction = {0.0f, 0.0f, false};
	currentActionIndex = 4; // neutral/no boost
}

void Agent::OnEpisodeEnd() {}

void Agent::Reset() {
	stepsUntilResample = 0;
	currentAction = {0.0f, 0.0f, false};
	currentActionIndex = 4;
}

void Agent::Update(float /*deltaTime*/) {
	if (car == nullptr) return;

	if (stepsUntilResample <= 0) {
		currentActionIndex = SampleRandomActionIndex();
		currentAction = DecodeActionIndex(currentActionIndex);
		stepsUntilResample = actionRepeatSteps;
	}

	ApplyAction(currentAction);
	stepsUntilResample--;
}

Agent::Action Agent::CurrentAction() const { return currentAction; }
int Agent::CurrentActionIndex() const { return currentActionIndex; }

Agent::Action Agent::DecodeActionIndex(int actionIndex) const {
	// Layout: driveIdx ∈ {0,1,2} -> {-1,0,1}
	//         steerIdx ∈ {0,1,2} -> {-1,0,1}
	//         boostIdx ∈ {0,1}   -> {false,true}
	// index = driveIdx*6 + steerIdx*2 + boostIdx
	int driveIdx = actionIndex / 6; // 0..2
	int rem = actionIndex % 6;
	int steerIdx = rem / 2; // 0..2
	int boostIdx = rem % 2; // 0..1

	int driveDisc = driveIdx - 1; // maps 0,1,2 -> -1,0,1
	int steerDisc = steerIdx - 1; // maps 0,1,2 -> -1,0,1

	Action a;
	a.drive = DiscreteToFloat(driveDisc);
	a.steer = DiscreteToFloat(steerDisc);
	a.boost = (boostIdx == 1);
	return a;
}

int Agent::EncodeAction(const Action& a) const {
	int driveDisc = (a.drive < 0.0f ? -1 : (a.drive > 0.0f ? 1 : 0));
	int steerDisc = (a.steer < 0.0f ? -1 : (a.steer > 0.0f ? 1 : 0));
	int boostIdx = a.boost ? 1 : 0;

	int driveIdx = driveDisc + 1; // -1,0,1 -> 0,1,2
	int steerIdx = steerDisc + 1; // -1,0,1 -> 0,1,2
	return driveIdx * 6 + steerIdx * 2 + boostIdx;
}

void Agent::ApplyAction(const Action& action) {
	car->SetDriving(action.drive);
	car->SetSteering(action.steer);
	car->SetBoost(action.boost);
}

int Agent::SampleRandomActionIndex() {
	return rng->actionDist(rng->engine);
}



