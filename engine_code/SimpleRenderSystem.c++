#define GLM_FORCE_RADIANS
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>
#include <memory>
#include <vector>
#include <algorithm>
#include <stdexcept>
#include <GLFW/glfw3.h>
#include <vulkan/vulkan_core.h>
#include <glm/gtc/matrix_inverse.hpp>
#include <glm/gtc/constants.hpp>
#include "SimpleRenderSystem.hpp"
#include "EnginePipeline.hpp"
namespace engine{
    struct SimplePushConstantData{
        glm::mat4 modelMatrix{1.f};
        glm::mat4 normalMatrix{1.f};
        uint32_t firstVertex = 0;
        uint32_t firstIndex = 0;
        uint32_t vertexCount = 0;
        uint32_t indexCount = 0;
        uint32_t trianglesPerTask = 1;
        uint32_t firstBatch;
        float time = 0.f;
    };
    struct SkyboxPushConstantData{
        glm::mat4 inverseViewProjection{1.f};
        glm::vec4 cameraPositionTime{0.f};
    };
    SimpleRenderSystem::SimpleRenderSystem(EngineDevice& device, VkRenderPass renderPass, VkDescriptorSetLayout globalSetLayout, VkDescriptorSetLayout textureSetLayout) : engineDevice{device}{
        meshSetLayout = EngineDescriptorSetLayout::Builder(engineDevice)
            .addBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_MESH_BIT_EXT)
            .addBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_MESH_BIT_EXT)
            .addBinding(2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_TASK_BIT_EXT)
            .build();
        createPipelineLayout(globalSetLayout, textureSetLayout);
        createPipeline(renderPass);
    }
    SimpleRenderSystem::~SimpleRenderSystem(){
        skyboxPipeline.reset();
        vkDestroyPipelineLayout(engineDevice.device(), skyboxPipelineLayout, nullptr);
        vkDestroyPipelineLayout(engineDevice.device(), pipelineLayout, nullptr);
    }
    void SimpleRenderSystem::setMeshDescriptorPool(EngineDescriptorPool& pool){EngineModel::setMeshDescriptors(*meshSetLayout, pool);}
    void SimpleRenderSystem::createPipelineLayout(VkDescriptorSetLayout globalSetLayout, VkDescriptorSetLayout textureSetLayout){
        VkPushConstantRange pushConstantRange{};
        pushConstantRange.stageFlags =
            VK_SHADER_STAGE_VERTEX_BIT|
            VK_SHADER_STAGE_MESH_BIT_EXT|
            VK_SHADER_STAGE_TASK_BIT_EXT|
            VK_SHADER_STAGE_FRAGMENT_BIT|
            VK_SHADER_STAGE_TESSELLATION_EVALUATION_BIT;
        pushConstantRange.offset = 0;
        pushConstantRange.size = sizeof(SimplePushConstantData);
        std::vector<VkDescriptorSetLayout> descriptorSetLayouts{globalSetLayout, textureSetLayout, meshSetLayout->getDescriptorSetLayout()};
        VkPipelineLayoutCreateInfo pipelineLayoutInfo{};
        pipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
        pipelineLayoutInfo.setLayoutCount = static_cast<uint32_t>(descriptorSetLayouts.size());
        pipelineLayoutInfo.pSetLayouts = descriptorSetLayouts.data();;
        pipelineLayoutInfo.pushConstantRangeCount = 1;
        pipelineLayoutInfo.pPushConstantRanges = &pushConstantRange;
        VkPushConstantRange skyboxPushRange{};
        skyboxPushRange.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
        skyboxPushRange.offset = 0;
        skyboxPushRange.size = sizeof(SkyboxPushConstantData);

        VkPipelineLayoutCreateInfo skyboxLayoutInfo{};
        skyboxLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
        skyboxLayoutInfo.pushConstantRangeCount = 1;
        skyboxLayoutInfo.pPushConstantRanges = &skyboxPushRange;

        if(vkCreatePipelineLayout(engineDevice.device(), &skyboxLayoutInfo, nullptr, &skyboxPipelineLayout) != VK_SUCCESS)
            throw std::runtime_error("Failed to create skybox pipeline layout");
        if(vkCreatePipelineLayout(engineDevice.device(), &pipelineLayoutInfo, nullptr, &pipelineLayout) != VK_SUCCESS)
            throw std::runtime_error("failed to create pipeline layout");
    }
    void SimpleRenderSystem::createPipeline(VkRenderPass renderPass){
        assert(pipelineLayout != nullptr && "Cannot create pipeline before pipeline layout");
        PipelineConfigInfo pipelineConfig{};
        EnginePipeline::defultPipelineConfigInfo(pipelineConfig);
        pipelineConfig.renderPass = renderPass;
        pipelineConfig.pipelineLayout = pipelineLayout;
        engineThreeDPipeline = std::make_unique<EnginePipeline>(
            engineDevice,
            "../shaders/ThreeDVert.vert.spv",
            "../shaders/Frag.frag.spv",
            pipelineConfig
        );
        engineTwoDPipeline = std::make_unique<EnginePipeline>(
            engineDevice,
            "../shaders/TwoDVert.vert.spv",
            "../shaders/Frag.frag.spv",
            pipelineConfig
        );
        engineMeshPipeline = std::make_unique<EnginePipeline>(
            engineDevice,
            "../shaders/Task.task.spv",
            "../shaders/Mesh.mesh.spv",
            "../shaders/MeshFrag.frag.spv",
            pipelineConfig
        );
        engineTessPipeline = std::make_unique<EnginePipeline>(
            engineDevice,
            "../shaders/ThreeDVert.vert.spv",
            "../shaders/TessControl.tesc.spv",
            "../shaders/TessEval.tese.spv",
            "../shaders/Frag.frag.spv",
            pipelineConfig
        );
        PipelineConfigInfo skyboxConfig{};
        EnginePipeline::defultPipelineConfigInfo(skyboxConfig);
        skyboxConfig.renderPass = renderPass;
        skyboxConfig.pipelineLayout = skyboxPipelineLayout;
        skyboxConfig.depthStencilInfo.depthTestEnable = VK_FALSE;
        skyboxConfig.depthStencilInfo.depthWriteEnable = VK_FALSE;
        skyboxConfig.rasterizationInfo.cullMode = VK_CULL_MODE_NONE;
        skyboxPipeline = std::make_unique<EnginePipeline>(
            engineDevice,
            "../shaders/Skybox.vert.spv",
            "../shaders/Skybox.frag.spv",
            skyboxConfig
        );
        PipelineConfigInfo fogConfig{};
        EnginePipeline::defultPipelineConfigInfo(fogConfig);
        fogConfig.renderPass = renderPass;
        fogConfig.pipelineLayout = pipelineLayout;
        fogConfig.colorBlendAttachment.blendEnable = VK_TRUE;
        fogConfig.colorBlendAttachment.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
        fogConfig.colorBlendAttachment.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        fogConfig.colorBlendAttachment.colorBlendOp = VK_BLEND_OP_ADD;
        fogConfig.colorBlendAttachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
        fogConfig.colorBlendAttachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        fogConfig.colorBlendAttachment.alphaBlendOp = VK_BLEND_OP_ADD;
        fogConfig.depthStencilInfo.depthTestEnable = VK_TRUE;
        fogConfig.depthStencilInfo.depthWriteEnable = VK_FALSE;
        engineFogPipeline = std::make_unique<EnginePipeline>(
            engineDevice,
            "../shaders/Fog.task.spv",
            "../shaders/Fog.mesh.spv",
            "../shaders/Fog.frag.spv",
            fogConfig
        );
    }
    void SimpleRenderSystem::renderGameObjects(std::vector<EngineGameObject*> gameObjects, FrameInfo& frameInfo){
        if(!gameObjects.empty() && gameObjects[0]->skybox){
            skyboxTime += frameInfo.frameTime;
            skyboxPipeline->bind(frameInfo.commandBuffer);
            SkyboxPushConstantData skyboxPush{};
            glm::mat4 view = frameInfo.camera.getView();
            glm::mat4 projection = frameInfo.camera.getProjection();
            skyboxPush.inverseViewProjection = glm::inverse(projection * view);
            skyboxPush.cameraPositionTime = glm::vec4(
                glm::vec3(glm::inverse(view)[3]),
                skyboxTime
            );
            vkCmdPushConstants(
                frameInfo.commandBuffer,
                skyboxPipelineLayout,
                VK_SHADER_STAGE_FRAGMENT_BIT,
                0,
                sizeof(SkyboxPushConstantData),
                &skyboxPush
            );
            vkCmdDraw(frameInfo.commandBuffer, 3, 1, 0, 0);
        }
        std::vector<EngineGameObject*> meshObjects;
        std::vector<EngineGameObject*> tessObjects;
        std::vector<EngineGameObject*> twoDObjects;
        for(auto* obj : gameObjects){
            if(obj->renderType == "mesh") meshObjects.push_back(obj);
            else if(obj->renderType == "tess") tessObjects.push_back(obj);
            else if(obj->renderType == "twoD") twoDObjects.push_back(obj);
        }
        skyboxTime+=frameInfo.frameTime;
        engineTessPipeline->bind(frameInfo.commandBuffer);
        vkCmdBindDescriptorSets(
            frameInfo.commandBuffer,
            VK_PIPELINE_BIND_POINT_GRAPHICS,
            pipelineLayout,0,1,
            &frameInfo.globalDescriptorSet,0,nullptr
        );
        for(auto* obj:tessObjects){
            if(!obj->visible||!obj->model) continue;
            obj->model->bind(frameInfo.commandBuffer);
            SimplePushConstantData push{};
            push.modelMatrix=obj->transform.mat4();
            push.normalMatrix=obj->transform.normalMatrix();
            push.time=skyboxTime;
            vkCmdPushConstants(
                frameInfo.commandBuffer,
                pipelineLayout,
                VK_SHADER_STAGE_VERTEX_BIT|
                VK_SHADER_STAGE_TESSELLATION_EVALUATION_BIT,
                0,sizeof(SimplePushConstantData),&push
            );
            obj->model->draw(frameInfo.commandBuffer,pipelineLayout);
        }
        for(auto* obj : meshObjects){
            engineMeshPipeline->bind(frameInfo.commandBuffer);
            auto drawMeshTasks = reinterpret_cast<PFN_vkCmdDrawMeshTasksEXT>(vkGetDeviceProcAddr(engineDevice.device(), "vkCmdDrawMeshTasksEXT"));
            if(!drawMeshTasks) throw std::runtime_error("Failed to load vkCmdDrawMeshTasksEXT");
            vkCmdBindDescriptorSets(frameInfo.commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pipelineLayout, 0, 1, &frameInfo.globalDescriptorSet, 0, nullptr);
            for(auto* obj : meshObjects){
                if(!obj->visible || !obj->model) continue;
                VkDescriptorSet meshSet = obj->model->getMeshDescriptorSet();
                vkCmdBindDescriptorSets(frameInfo.commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pipelineLayout, 2, 1, &meshSet, 0, nullptr);            
                SimplePushConstantData push{};
                push.modelMatrix = obj->transform.mat4();
                push.normalMatrix = obj->transform.normalMatrix();
                vkCmdPushConstants(frameInfo.commandBuffer, pipelineLayout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT |
                    VK_SHADER_STAGE_TASK_BIT_EXT | VK_SHADER_STAGE_MESH_BIT_EXT, 0, sizeof(SimplePushConstantData), &push);
                for(const auto& primitive : obj->model->getPrimitives()){
                    push.firstVertex = primitive.firstVertex;
                    push.firstIndex = primitive.firstIndex;
                    push.vertexCount = primitive.vertexCount;
                    push.indexCount = primitive.indexCount;
                    push.firstBatch = primitive.firstBatch;
                    uint32_t textureIndex = primitive.textureIndex < 0 ? 0 : static_cast<uint32_t>(primitive.textureIndex + 1);
                    VkDescriptorSet textureSet = obj->model->getTextureDescriptorSet(textureIndex);
                    vkCmdBindDescriptorSets(frameInfo.commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
                        pipelineLayout, 1, 1, &textureSet, 0, nullptr);
                    const auto& limits = engineDevice.getMeshShaderProperties();
                    uint32_t trianglesPerTask = std::min({85u,limits.maxMeshOutputVertices / 3,limits.maxMeshOutputPrimitives});
                    if(trianglesPerTask == 0) throw std::runtime_error("Mesh shader limits are insufficient");
                    push.trianglesPerTask = trianglesPerTask;
                    vkCmdPushConstants(frameInfo.commandBuffer, pipelineLayout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_TASK_BIT_EXT | VK_SHADER_STAGE_MESH_BIT_EXT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(SimplePushConstantData), &push);
                    uint32_t triangleCount = primitive.indexCount > 0 ? primitive.indexCount / 3 : primitive.vertexCount / 3;
                    uint32_t taskCount = (triangleCount + trianglesPerTask - 1) / trianglesPerTask;
                    drawMeshTasks(frameInfo.commandBuffer, taskCount, 1, 1);            
                }
            }
        }
        auto drawMeshTasks = reinterpret_cast<PFN_vkCmdDrawMeshTasksEXT>(
            vkGetDeviceProcAddr(engineDevice.device(), "vkCmdDrawMeshTasksEXT")
        );
        if(!drawMeshTasks) throw std::runtime_error("Failed to load vkCmdDrawMeshTasksEXT");
        engineFogPipeline->bind(frameInfo.commandBuffer);
        vkCmdBindDescriptorSets(
            frameInfo.commandBuffer,
            VK_PIPELINE_BIND_POINT_GRAPHICS,
            pipelineLayout,
            0,
            1,
            &frameInfo.globalDescriptorSet,
            0,
            nullptr
        );
        drawMeshTasks(frameInfo.commandBuffer, 1, 1, 1);
        for(auto* obj : twoDObjects){
            if(!obj->visible || !obj->model) continue;
            engineTwoDPipeline->bind(frameInfo.commandBuffer);
            vkCmdBindDescriptorSets(frameInfo.commandBuffer,VK_PIPELINE_BIND_POINT_GRAPHICS,pipelineLayout,0,1,&frameInfo.globalDescriptorSet,0,nullptr);
            VkDescriptorSet textureSet = obj->model->getTextureDescriptorSet(0);
            vkCmdBindDescriptorSets(frameInfo.commandBuffer,VK_PIPELINE_BIND_POINT_GRAPHICS,pipelineLayout,1,1,&textureSet,0,nullptr);
            SimplePushConstantData push{};
            push.modelMatrix = obj->transform.mat4();
            push.normalMatrix = obj->transform.normalMatrix();
            vkCmdPushConstants(frameInfo.commandBuffer,pipelineLayout,VK_SHADER_STAGE_VERTEX_BIT|VK_SHADER_STAGE_FRAGMENT_BIT,0,sizeof(SimplePushConstantData),&push);
            obj->model->bind(frameInfo.commandBuffer);
            obj->model->draw(frameInfo.commandBuffer,pipelineLayout);
        }
    }
}