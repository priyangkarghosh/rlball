#pragma once
#include "raylib/raylib.h"

class Scene {
public:
    static Scene* currentScene;
    virtual ~Scene() = default;

    virtual void Load() {}
    virtual void Unload() {}

    virtual void Update(float deltaTime) {}
    virtual void FixedUpdate(float fixedDeltaTime) {}
    virtual void Draw() {}

    // scene management
    static void LoadScene(Scene* newScene);
};
