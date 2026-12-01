#include <thread>
#define GLM_FORCE_RADIANS
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <memory>
#include <unordered_map>
#include <chrono>
#include <functional>
#include <glm/glm.hpp>
#include <GLFW/glfw3.h>
#include <iostream>
#include <thread>
#include <vulkan/vulkan_core.h>
#include <glm/gtc/constants.hpp>
#include <glm/detail/qualifier.hpp>
#include "KeyboardMovementController.hpp"
#include "EngineInputController.hpp"
#include "SimpleRenderSystem.hpp"
#include "EngineDescriptors.hpp"
#include "EngineGameObject.hpp"
#include "EnginePhysics.hpp"
#include "EngineFrameInfo.hpp"
#include "EngineSwapChain.hpp"
#include "EngineCamera.hpp"
#include "EngineBuffer.hpp"
#include "EngineSceen.hpp"
#include "EngineMain.hpp"
#include "EngineCollision.hpp"
namespace engine{
    float EngineMain::defultLight = -1;
    bool EngineMain::fpsLimited = false;
    float EngineMain::fpsMax = 60;
    EngineMain* EngineMain::instance = nullptr;
    EngineDevice* Sceen::engineDevice = nullptr;
    Sceen* EngineMain::currentSceen = nullptr;
    std::vector<EngineGameObject>* EngineMain::*gameObjects = nullptr;
    EngineMain::EngineMain(){ 
        instance = GetSelf();
        globalPool = EngineDescriptorPool::Builder(engineDevice)
            .setMaxSets(1000)
            .addPoolSize(VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, EngineSwapChain::MAX_FRAMES_IN_FLIGHT)
            .addPoolSize(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 998)
            .addPoolSize(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2000)
            .build();
    }
    EngineMain::~EngineMain(){}
    EngineMain* EngineMain::GetSelf(){return this;}
    namespace{
        struct Cell{
            int x,y,z;
            bool operator==(const Cell& other)const{return x==other.x&&y==other.y&&z==other.z;}
        };
        struct CellHash{
            size_t operator()(const Cell& c)const{
                size_t h=std::hash<int>{}(c.x);
                h^=std::hash<int>{}(c.y)+0x9e3779b9+(h<<6)+(h>>2);
                h^=std::hash<int>{}(c.z)+0x9e3779b9+(h<<6)+(h>>2);
                return h;
            }
        };
        Cell GetCell(const glm::vec3& position,float size){
            return{
                static_cast<int>(std::floor(position.x/size)),
                static_cast<int>(std::floor(position.y/size)),
                static_cast<int>(std::floor(position.z/size))
            };
        }
    }
    void EngineMain::run(){
        std::vector<std::unique_ptr<EngineBuffer>> uboBuffers(EngineSwapChain::MAX_FRAMES_IN_FLIGHT);
        for(int i = 0; i < uboBuffers.size(); i++){
          uboBuffers[i] = std::make_unique<EngineBuffer>(engineDevice, sizeof(GlobalUbo), 1, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, 
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT);  
            uboBuffers[i]->map();
        }
        auto globalSetLayout = EngineDescriptorSetLayout::Builder(engineDevice)
            .addBinding(0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_TASK_BIT_EXT | VK_SHADER_STAGE_MESH_BIT_EXT | VK_SHADER_STAGE_FRAGMENT_BIT)
            .build();
        std::vector<VkDescriptorSet> globalDescriptorSets(EngineSwapChain::MAX_FRAMES_IN_FLIGHT);
        for(int i = 0; i < globalDescriptorSets.size(); i++){
            auto bufferInfo = uboBuffers[i]->descriptorInfo();
            EngineDescriptorWriter(*globalSetLayout, *globalPool)
                .writeBuffer(0, &bufferInfo)
                .build(globalDescriptorSets[i]);
        }
        auto textureSetLayout = EngineDescriptorSetLayout::Builder(engineDevice)
            .addBinding(0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT)
            .build();
        EngineModel::setTextureDescriptors(*textureSetLayout, *globalPool);
        SimpleRenderSystem simpleRenderSystem{engineDevice, engineRenderer.getSwapChainRenderPass(), globalSetLayout->getDescriptorSetLayout(), textureSetLayout->getDescriptorSetLayout()};
        simpleRenderSystem.setMeshDescriptorPool(*globalPool);
        KeyboardMovementController cameraController{};
        Sceen::engineDevice = &engineDevice;
        KeyboardMovementController engineController{};
        try{SetInitialMethods();}catch(std::string e){};
        auto currentTime = std::chrono::high_resolution_clock::now();
        InputController::window = engineWindow.getGLFWwindow();
        int fps = 0;
        int oldFps;
        int framesLeftInSecond;
        float oldTime;
        bool firstFrame = true;
        auto nextFrame=std::chrono::steady_clock::now();
        const auto frameDuration=std::chrono::duration<double>(1.0/fpsMax);
        while(!engineWindow.shouldClose()){
            glfwPollEvents();
            fps++;
            auto newTime = std::chrono::high_resolution_clock::now();
            float frameTime = std::chrono::duration<float, std::chrono::seconds::period>(newTime - currentTime).count();
            currentTime = newTime;
            static auto lastSecond = std::chrono::steady_clock::now();
            auto newFPSTime = std::chrono::steady_clock::now();
            if(std::chrono::duration_cast<std::chrono::seconds>(newFPSTime - lastSecond).count() >= 1){
                lastSecond = newFPSTime;
                std::cout<<fps<<std::endl;
                oldFps = fps;
                fps = 0;
                if(fpsLimited) framesLeftInSecond = fpsMax;
            }
            //if(EngineCamera::mainCamera != nullptr) cameraController.moveInPlaneXZ(engineWindow.getGLFWwindow(), frameTime, *EngineCamera::mainCamera->viewerObject);
            if(firstFrame){
                if(startMethods.size() > 0) for(std::function<void()> method : startMethods) method();
                firstFrame = false;
            }
            if(updateMethods.size() > 0) for(std::function<void()> method : updateMethods) method();
            InputController::CallKeyMethods();
            if(EngineCamera::mainCamera != nullptr) EngineCamera::mainCamera->setViewYXZ(EngineCamera::mainCamera->viewerObject->transform.translation, EngineCamera::mainCamera->viewerObject->transform.rotation);
            float aspect = engineRenderer.getAspectRatio();
            if(EngineCamera::mainCamera != nullptr){
                if(EngineCamera::mainCamera->twoDementional) EngineCamera::mainCamera->setOrthographicProjection(EngineCamera::mainCamera->left, 
                    EngineCamera::mainCamera->right, EngineCamera::mainCamera->top, EngineCamera::mainCamera->bottom, 
                    EngineCamera::mainCamera->near, EngineCamera::mainCamera->far);
                else EngineCamera::mainCamera->setPerspectiveProjection(glm::radians(EngineCamera::mainCamera->fov), aspect, 
                    EngineCamera::mainCamera->near, EngineCamera::mainCamera->far);
            }
            if(auto commandBuffer = engineRenderer.beginFrame()){
                int frameIndex = engineRenderer.getFrameIndex();
                FrameInfo frameInfo{frameIndex, frameTime, commandBuffer, *EngineCamera::mainCamera, globalDescriptorSets[frameIndex]};
                GlobalUbo ubo{};
                ubo.defultLight = defultLight;
                if(EngineCamera::mainCamera != nullptr){
                    if(EngineCamera::mainCamera->twoDementional) ubo.projectionView = EngineCamera::mainCamera->getOrthographic() * EngineCamera::mainCamera->getView();
                    else ubo.projectionView = EngineCamera::mainCamera->getProjection() * EngineCamera::mainCamera->getView();
                }
                if(!gameObjects.empty()){
                    EnginePhysics::DictateGravity(gameObjects);
                    EnginePhysics::DictateVelocity(gameObjects, frameTime);
                    EnginePhysics::DictateAngularVelocity(gameObjects, frameTime);
                    EnginePhysics::ApplyVelocity(gameObjects, frameTime);
                    EnginePhysics::ApplyAngularVelocity(gameObjects, frameTime);
                    constexpr float CELL_SIZE = 50.f;
                    constexpr int CELL_RADIUS = 2;
                    std::unordered_map<Cell, std::vector<EngineGameObject*>, CellHash> spatialGrid;
                    spatialGrid.reserve(gameObjects.size());
                    for(EngineGameObject* object:gameObjects){
                        if(!object || !object->model) continue;
                        Cell cell = GetCell(object->transform.translation,CELL_SIZE);
                        spatialGrid[cell].push_back(object);
                    }
                    std::vector<std::pair<EngineGameObject*,EngineGameObject*>> collisionPairs;
                    for(const auto& [cell,objects] : spatialGrid){
                        for(int x =- CELL_RADIUS; x <= CELL_RADIUS; x++)
                            for(int y =- CELL_RADIUS; y <= CELL_RADIUS; y++)
                                for(int z =- CELL_RADIUS; z <= CELL_RADIUS; z++){
                                    Cell neighbor{cell.x + x, cell.y + y, cell.z + z};
                                    if(neighbor.x < cell.x || (neighbor.x == cell.x && neighbor.y < cell.y)|| (neighbor.x == cell.x && 
                                    neighbor.y == cell.y && neighbor.z < cell.z))continue;
                                    auto it=spatialGrid.find(neighbor);
                                    if(it == spatialGrid.end())continue;
                                    if(x == 0 && y == 0 && z == 0) 
                                        for(size_t i = 0; i < objects.size(); i++) 
                                            for(size_t j = i + 1 ; j < objects.size(); j++) collisionPairs.emplace_back(objects[i],objects[j]);
                                    else 
                                        for(EngineGameObject* object : objects) 
                                            for(EngineGameObject* collider : it->second) collisionPairs.emplace_back(object,collider);
                                }
                    }
                    EngineCollision::PrepareFrame(gameObjects);
                    auto collisions=EngineCollision::CheckCollisionsParallel(collisionPairs);
                    for(const auto& collision:collisions)
                        EngineCollision::DealWithCollision(collision.object, collision.collider, collision.collision);
                }
                uboBuffers[frameIndex]->writeToBuffer(&ubo);
                uboBuffers[frameIndex]->flush();
                engineRenderer.beginSwapChainRenderPass(commandBuffer);
                simpleRenderSystem.renderGameObjects(gameObjects, frameInfo);
                if(fpsLimited){
                    nextFrame += std::chrono::duration_cast<std::chrono::steady_clock::duration>(frameDuration);
                    std::this_thread::sleep_until(nextFrame);
                    if(std::chrono::steady_clock::now() > nextFrame + frameDuration) nextFrame = std::chrono::steady_clock::now();
                }
                engineRenderer.endSwapChainRenderPass(commandBuffer);
                engineRenderer.endFrame();
            }
        }
        vkDeviceWaitIdle(engineDevice.device());
    }
    void EngineMain::SetLightLevel(float level){defultLight = level;}
    void EngineMain::LoadGameObjects(Sceen& sceen){instance->gameObjects = sceen.gameObjects;}
    void EngineMain::UnloadGameObjects(){instance->gameObjects.clear();}
    void EngineMain::MakeMethodOnStart(std::function<void()> method){startMethods.push_back(method);}
    void EngineMain::MakeMethodOnUpdate(std::function<void()> method){updateMethods.push_back(method);}
}