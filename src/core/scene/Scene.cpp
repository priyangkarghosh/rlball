#include "core/scene/scene.hpp"

Scene* Scene::currentScene = nullptr;
void Scene::LoadScene(Scene* newScene) {
    if (!newScene) return;

    if (currentScene) {
        currentScene->Unload();
        delete currentScene;
    }

    currentScene = newScene;
    currentScene->Load();
}