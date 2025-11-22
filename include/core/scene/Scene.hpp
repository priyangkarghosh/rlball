#pragma once
#include "raylib/raylib.h"
#include <iostream>

class Scene {
public:
    static Scene* currentScene;
    static Scene* pendingScene;

    virtual ~Scene() = default;

    virtual const char* Name() const { return "Scene"; }

    virtual void Load() {}
    virtual void Unload() {}

    virtual void Update(float deltaTime) {}
    virtual void FixedUpdate(float fixedDeltaTime) {}
    virtual void Draw() {}

    // scene management
    static void LoadScene(Scene* newScene);
    static void ProcessSceneChange();
};
