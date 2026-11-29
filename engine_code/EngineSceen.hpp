#pragma once
#include <vulkan/vulkan_core.h>
#include <optional>
#include <future>
#include <vector>
#include "EngineModel.hpp"
#include "EngineDevice.hpp"
#include "EngineGameObject.hpp"
namespace engine{
    struct PendingModel{
	    EngineGameObject* object;
        std::future<std::shared_ptr<EngineModel>> future;
    };
    struct Sceen{
        std::vector<EngineGameObject*> gameObjects;
        std::string name;
        Sceen(std::string nameTemp);
        std::vector<PendingModel> pendingModels;
        static EngineDevice* engineDevice;
        void ProcessPendingModels();
        bool AddObject(EngineGameObject* object);
        bool RemoveObject(std::optional<EngineGameObject*> object, std::optional<std::string> name);
        EngineGameObject* CreateObject(std::string renderWith, std::string modelPath, std::string modelName, std::optional<glm::vec3> threeDementionalTranslation = std::nullopt, 
        std::optional<glm::vec3> threeDementionalScale = std::nullopt, std::optional<glm::vec3> threeDementionalRotation = std::nullopt, std::optional<glm::vec2> twoDementionalTranslation = std::nullopt, 
        std::optional<glm::vec2> twoDementionalScale = std::nullopt, std::optional<glm::vec2> twoDementionalRotation = std::nullopt);
        ~Sceen();
        Sceen(const Sceen &) = delete;
        Sceen &operator=(const Sceen &) = delete;
    };
}