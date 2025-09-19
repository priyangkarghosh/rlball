#pragma once
#include "raylib/raylib.h"

class Scene {
public:
    virtual ~Scene() = default;

    virtual void Update() = 0;
    virtual void Draw() = 0;
    virtual void Load() {}
    virtual void Unload() {}

    // Scene Management
    static Scene* currentScene;
    static void LoadScene(Scene* newScene);
};
