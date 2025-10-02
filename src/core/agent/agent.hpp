#pragma once

#include <cstdint>
#include "core/entity/car.hpp"

// Minimal agent shell for future RL integration. Now uses a DISCRETE action space.
// Action space (size = 18):
// drive ∈ {-1, 0, 1}, steer ∈ {-1, 0, 1}, boost ∈ {0, 1}
class Agent {
public:
	struct Action {
		float drive;   // {-1, 0, 1}
		float steer;   // {-1, 0, 1}
		bool boost;    // {false, true}
	};

	explicit Agent(Car* controlledCar);

	// Number of discrete actions available.
	int NumActions() const;

	// Set action directly by discrete index [0, NumActions()-1].
	void SetActionByIndex(int actionIndex);

	// Set how many fixed steps to hold each action.
	void SetActionRepeat(int steps);

	// For reproducibility in experiments.
	void SetRandomSeed(uint32_t seed);

	// Episode lifecycle hooks (stubs for RL frameworks).
	void OnEpisodeBegin();
	void OnEpisodeEnd();
	void Reset();

	// Optionally consume observations (stub placeholder for RL integration).
	template <typename Observation>
	void Observe(const Observation& /*obs*/) {}

	// Step the agent: sample/hold a discrete action and apply it to the car.
	void Update(float deltaTime);

	// Expose current action/state (useful for logging/visualization).
	Action CurrentAction() const;
	int CurrentActionIndex() const;

private:
	// Helpers
	Action DecodeActionIndex(int actionIndex) const;
	int EncodeAction(const Action& a) const;
	void ApplyAction(const Action& action);
	int SampleRandomActionIndex();

private:
	Car* car;

	int actionRepeatSteps;
	int stepsUntilResample;

	Action currentAction;
	int currentActionIndex;

	// Pimpl for RNG to avoid exposing <random> here
	struct RNGState;
	RNGState* rng;
};


