#define WIN32_LEAN_AND_MEAN
#define NOGDI
#define NOMINMAX
#define NODRAWTEXT
#define NOUSER
#define NOKERNEL
#define NOCOMM
#define NOSERVICE
#define NOHELP
#define NOMCX
#define NOWINRES
#define NOWINOFFSETS
#define NOWINMESSAGES
#define NOWINSTYLES
#define NOMSG
#define NOPROFILER
#define NOMETAFILE
#define NOICONS
#define NOKEYSTATES
#define NORASTEROPS

#include <random>
#include <algorithm>
#include <iostream>
#include <sstream>
#include <nlohmann/json.hpp>
#include "core/agent/agent.hpp"
#include "core/scene/game_scene.hpp"

#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #pragma comment(lib, "ws2_32.lib")
    #define CLOSESOCKET closesocket
#else
    #include <sys/socket.h>
    #include <arpa/inet.h>
    #include <unistd.h>
    #define CLOSESOCKET close
#endif

using json = nlohmann::json;

// ====================================================================
// RNG state for fallback random actions
// ====================================================================
struct Agent::RNGState {
    std::mt19937 engine;
    std::uniform_int_distribution<int> actionDist;

    RNGState()
        : engine(std::random_device{}()), actionDist(0, 17) {}
};

static inline float DiscreteToFloat(int v) {
    return static_cast<float>(v);
}

// ====================================================================
// Constructor / destructor
// ====================================================================
Agent::Agent(Car& controlledCar)
    : car(controlledCar),
      actionRepeatSteps(10),
      stepsUntilResample(0),
      currentAction{0.0f, 0.0f, false},
      currentActionIndex(4),
      rng(new RNGState()),
      useInference(false),
      sockfd(-1),
      agentID(1),
      parentScene(nullptr) {}

Agent::~Agent() {
    if (sockfd != -1) {
        CLOSESOCKET(sockfd);
#ifdef _WIN32
        WSACleanup();
#endif
    }
}

// ====================================================================
// Network setup for inference mode
// ====================================================================
bool Agent::ConnectToInferenceServer(const std::string& host, int port) {
#ifdef _WIN32
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2,2), &wsaData) != 0) {
        std::cerr << "[Agent] WSAStartup failed\n";
        return false;
    }
#endif

    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        std::cerr << "[Agent] Failed to create socket\n";
        return false;
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
#ifdef _WIN32
    inet_pton(AF_INET, host.c_str(), &addr.sin_addr);
#else
    inet_aton(host.c_str(), &addr.sin_addr);
#endif

    std::cerr << "[DEBUG] Connecting to " << host << ":" << port << "...\n";
	if (connect(sockfd, (sockaddr*)&addr, sizeof(addr)) < 0) {
		int err = WSAGetLastError();
		std::cerr << "[Agent] connect() failed with error code: " << err << "\n";
		CLOSESOCKET(sockfd);
		sockfd = -1;
		return false;
	}

    useInference = true;
    std::cout << "[Agent] Connected to PPO inference server at " << host << ":" << port << "\n";
    return true;
}

// ====================================================================
// Core behavior
// ====================================================================
int Agent::NumActions() const { return 18; }

void Agent::SetActionByIndex(int actionIndex) {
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
    currentActionIndex = 4;
}

void Agent::OnEpisodeEnd() {}

void Agent::Reset() {
    stepsUntilResample = 0;
    currentAction = {0.0f, 0.0f, false};
    currentActionIndex = 4;
}

// ====================================================================
// Update — now queries the PPO model over socket
// ====================================================================
void Agent::Update(float /*deltaTime*/) {
    if (!useInference) {
        // fallback random controller
        if (stepsUntilResample <= 0) {
            currentActionIndex = SampleRandomActionIndex();
            currentAction = DecodeActionIndex(currentActionIndex);
            stepsUntilResample = actionRepeatSteps;
        }
        ApplyAction(currentAction);
        stepsUntilResample--;
        return;
    }

    // --- Inference mode ---
    if (!parentScene) {
        std::cerr << "[Agent] No parent scene linked; cannot get observation.\n";
        return;
    }

    auto obs = parentScene->GetObservation(agentID);

	json req;
	req["cmd"] = "act";
	req["obs"] = {
		obs.agent_x, obs.agent_y,
		obs.player_x, obs.player_y,
		obs.ball_x,  obs.ball_y
	};

	std::string msg = req.dump() + "\n";
	send(sockfd, msg.c_str(), (int)msg.size(), 0);

    char buffer[256];
    int bytes = recv(sockfd, buffer, sizeof(buffer) - 1, 0);
    if (bytes <= 0) return;
    buffer[bytes] = '\0';

    try {
        json resp = json::parse(buffer);
        currentActionIndex = resp.value("action", 0);
    } catch (...) {
        currentActionIndex = SampleRandomActionIndex();
    }

    currentAction = DecodeActionIndex(currentActionIndex);
    ApplyAction(currentAction);
}

// ====================================================================
// Action encoding helpers
// ====================================================================
Agent::Action Agent::DecodeActionIndex(int actionIndex) const {
    int driveIdx = actionIndex / 6;
    int rem = actionIndex % 6;
    int steerIdx = rem / 2;
    int boostIdx = rem % 2;

    int driveDisc = driveIdx - 1;
    int steerDisc = steerIdx - 1;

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

    int driveIdx = driveDisc + 1;
    int steerIdx = steerDisc + 1;
    return driveIdx * 6 + steerIdx * 2 + boostIdx;
}

void Agent::ApplyAction(const Action& action) {
    car.SetDriving(action.drive * 0.12f);
    car.SetSteering(action.steer * 0.08f);
    car.SetBoost(action.boost);
}

int Agent::SampleRandomActionIndex() {
    return rng->actionDist(rng->engine);
}
