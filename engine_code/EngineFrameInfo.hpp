#pragma once
#include <vulkan/vulkan.h>
#include "EngineCamera.hpp"
namespace engine{
    struct FrameInfo{
        int frameIndex;
        float frameTime;
        VkCommandBuffer commandBuffer;
        EngineCamera &camera;
        VkDescriptorSet globalDescriptorSet;
    };
}