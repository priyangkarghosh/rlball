#include "core/scene/scene.hpp"
#include <iostream>

Scene* Scene::currentScene = nullptr;
Scene* Scene::pendingScene = nullptr;

void Scene::LoadScene(Scene* newScene) {
    if (!newScene) return;
    pendingScene = newScene;  // queue it instead of switching immediately
}

void Scene::ProcessSceneChange() {
    if (pendingScene) {
        if (currentScene) {
            currentScene->Unload();
            delete currentScene;
        }
        currentScene = pendingScene;
        currentScene->Load();
        pendingScene = nullptr;
        std::cout << "[TRACE] Scene::ProcessSceneChange: scene swapped" << std::endl;
    }
}