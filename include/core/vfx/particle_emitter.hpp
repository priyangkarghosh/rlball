#include "raylib/raylib.h"
#include "core/vfx/particle.hpp"
#include <vector>
#include <memory>

class ParticleEmitter {
private:
    bool active;
    Vector2 position;

    const int maxParticles;
    std::unique_ptr<Particle> templateParticle;
    std::unique_ptr<Particle>* particles;
    std::vector<int> freeIndices;

    float emissionRate;
    float emissionAccumulator;

public:
    ParticleEmitter(std::unique_ptr<Particle> base, int max, float rate, Vector2 pos);
    ~ParticleEmitter();

    void SetActive(bool a) { active = a; }
    void SetPosition(Vector2 pos) { position = pos; }
};