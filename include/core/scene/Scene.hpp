#pragma once
#include "raylib/raylib.h"

class Scene {
public:
    static Scene* currentScene;
    virtual ~Scene() = default;

    virtual void Load() {}
    virtual void Unload() {}

    virtual void Update(float deltaTime) = 0;
    virtual void FixedUpdate(float fixedDeltaTime) = 0;
    virtual void Draw() = 0;

    // scene management
    static void LoadScene(Scene* newScene);
};
