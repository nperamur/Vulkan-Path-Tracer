
#ifndef VULKAN_TEST_SHADERPIPELINE_H
#define VULKAN_TEST_SHADERPIPELINE_H
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

#include "ShaderProgram.h"
#include <vulkan/vulkan.hpp>
#include <vulkan/vulkan_raii.hpp>
#include "vk_mem_alloc.h"

class ShaderPipeline {
    protected:
        VmaAllocator* allocator;
        vk::raii::Device* device;
        std::string identifier;
        std::vector<ShaderProgram> shaders;
    public:
        virtual ~ShaderPipeline() = default;


        ShaderPipeline(std::string str, vk::raii::Device &device, VmaAllocator &allocator);


        virtual void cleanUp();

        const std::string getIdentifier() const;

        VmaAllocator& getAllocator();

        vk::raii::Device& getDevice();

        virtual vk::raii::PipelineLayout& getPipelineLayout() = 0;

        virtual void bind(vk::raii::CommandBuffer& cmd, std::array<std::vector<vk::raii::DescriptorSet>, 3>& descriptorSets, int frameIndex) = 0;

        virtual void setUpPipeline(std::vector<vk::DescriptorSetLayout> descSetLayouts) = 0;
        virtual std::unique_ptr<ShaderPipeline> clone() = 0;
        virtual vk::ShaderStageFlags getShaderStageFlags();
protected:
        std::vector<vk::PipelineShaderStageCreateInfo> getStageCreateInfos();


};



#endif //VULKAN_TEST_SHADERPIPELINE_H
