ParticleEmitter(std::unique_ptr<Particle> base, int max, float rate, Vector2 pos)
    : templateParticle(std::move(base)),
        maxParticles(max),
        emissionRate(rate),
        position(pos),
        active(true),
        emissionAccumulator(0.0f)
{
    // Allocate array
    particles = new std::unique_ptr<Particle>[maxParticles];

    // Initialize free list
    freeIndices.reserve(maxParticles);
    for (int i = 0; i < maxParticles; ++i) {
        particles[i] = nullptr;
        freeIndices.push_back(i);
    }
}

~ParticleEmitter() {
    delete[] particles;
}

void SetActive(bool a) { active = a; }
void SetPosition(Vector2 pos) { position = pos; }

void Update(float dt) {
    // Emit new particles
    if (active && !freeIndices.empty()) {
        emissionAccumulator += dt * emissionRate;
        while (emissionAccumulator >= 1.0f && !freeIndices.empty()) {
            emissionAccumulator -= 1.0f;

            int index = freeIndices.back();
            freeIndices.pop_back();

            auto p = templateParticle->Clone();
            p->position = position;
            particles[index] = std::move(p);
        }
    }

    // Update particles
    for (int i = 0; i < maxParticles; ++i) {
        if (particles[i]) {
            particles[i]->Update(dt);
            if (particles[i]->lifetime <= 0) {
                particles[i] = nullptr;
                freeIndices.push_back(i);
            }
        }
    }
}

void Draw() const {
    for (int i = 0; i < maxParticles; ++i) {
        if (particles[i]) {
            particles[i]->Draw();
        }
    }
}