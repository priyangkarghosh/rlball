#include "core/scene/Scene.hpp"

Scene* Scene::currentScene = nullptr;

void Scene::LoadScene(Scene* newScene) {
    if (currentScene) {
        currentScene->Unload();
        delete currentScene;
    }
    currentScene = newScene;
    if (currentScene){
        currentScene->Load();
    }
}
