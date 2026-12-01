#include <vector>
#include <utility>
#include <future>
#include <chrono>
#include "EngineSceen.hpp"
#include "EngineGameObject.hpp"
namespace engine{
    engine::Sceen::Sceen(std::string tempName){name = tempName;}
    engine::Sceen::~Sceen(){
        gameObjects.clear();
    }
    EngineGameObject* Sceen::CreateObject(std::string renderWith, std::string modelPath, std::string modelName, std::optional<glm::vec3> threeDementionalTranslation, 
    std::optional<glm::vec3> threeDementionalScale, std::optional<glm::vec3> threeDementionalRotation, std::optional<glm::vec2> twoDementionalTranslation, 
    std::optional<glm::vec2> twoDementionalScale, std::optional<glm::vec2> twoDementionalRotation){
        EngineGameObject* object = EngineGameObject::CreateGameObject();
        if(modelPath == "") {
            modelPath = "../assets/scenes/Block.glb";
            object->visible = false;
        }
        object->renderType = renderWith;
        std::string path = modelPath;
        std::shared_ptr<EngineModel> engineModel = EngineModel::createModelFromFile(*Sceen::engineDevice, modelPath);
        object->name = modelName;
        if(engineModel) object->model = std::move(engineModel);
        object->twoDementional = true;
        object->transform.translation = *threeDementionalTranslation;
        object->transform.scale = *threeDementionalScale;
        object->transform.rotation = *threeDementionalRotation;
        gameObjects.push_back(object);
        return gameObjects.back();
    }
    void Sceen::ProcessPendingModels(){
        for(size_t i = 0; i < pendingModels.size();){
            auto& pending = pendingModels[i];
            if(pending.future.wait_for(std::chrono::seconds(0)) != std::future_status::ready){
                i++;
                continue;
            }
            auto model = pending.future.get();
            pending.object->model = std::move(model);
            pendingModels.erase(pendingModels.begin() + i);
        }
    }
    bool Sceen::AddObject(EngineGameObject* object){
        try{
            for(int i = 0; i < gameObjects.size(); i++) if(gameObjects[i]->name == object->name) return false;
            gameObjects.push_back(std::move(object));
            return true;
        }catch(const char* msg){return false;}
    }
    bool Sceen::RemoveObject(std::optional<EngineGameObject*> object, std::optional<std::string> name){
        try{
            if(object) for(int i = 0; i < gameObjects.size(); i++) if(gameObjects[i] == object) gameObjects.erase(gameObjects.begin() + i);
            else if(name) for(int i = 0; i < gameObjects.size(); i++) if(gameObjects[i]->name == *name) gameObjects.erase(gameObjects.begin() + i);
            else return false;
            return true;
        }catch(const char* msg){return false;}
    }
}