#ifndef VULKAN_TEST_SHADERREGISTRY_H
#define VULKAN_TEST_SHADERREGISTRY_H
#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>

#include "ShaderProgram.h"
#include <vulkan/vulkan.hpp>
#include <vulkan/vulkan_raii.hpp>

#include "ShaderPipeline.h"
#include "vk_mem_alloc.h"






class ShaderPair : public ShaderPipeline {
    std::optional<vk::PipelineRenderingCreateInfo> rasterPipeline;
    std::optional<vk::raii::PipelineLayout> rasterPipelineLayout;
    std::optional<vk::raii::Pipeline> rasterGraphicsPipeline;
    int numColorAttachments;
    std::vector<vk::Format> imageFormats;

    public:
    ShaderPair(std::string str, vk::raii::Device& device, std::vector<vk::Format> imageFormats, VmaAllocator& allocator, int numColorAttachments);



        void bind(vk::raii::CommandBuffer &cmd, std::array<std::vector<vk::raii::DescriptorSet>, 3>& descriptorSets, int frameIndex) override;
        vk::raii::PipelineLayout& getPipelineLayout() override;
        void setUpPipeline(std::vector<vk::DescriptorSetLayout> descSetLayouts);
        std::unique_ptr<ShaderPipeline> clone() override;

};



#endif //VULKAN_TEST_SHADERREGISTRY_H
