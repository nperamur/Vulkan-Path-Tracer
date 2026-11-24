
#include "ShaderPipeline.h"

#include <cstring>
#include <vk_mem_alloc.h>

ShaderPipeline::ShaderPipeline(std::string str, vk::raii::Device& device,  VmaAllocator& allocator) {
    this->device = &device;
    this->allocator = &allocator;
    this->identifier = str;
}

void ShaderPipeline::cleanUp() {
}


const std::string ShaderPipeline::getIdentifier() const {
    return identifier;
}

VmaAllocator& ShaderPipeline::getAllocator() {
    return *allocator;
}

vk::raii::Device& ShaderPipeline::getDevice() {
    return *device;
}


vk::ShaderStageFlags ShaderPipeline::getShaderStageFlags() {
    return vk::ShaderStageFlagBits::eVertex | vk::ShaderStageFlagBits::eFragment;
}


std::vector<vk::PipelineShaderStageCreateInfo> ShaderPipeline::getStageCreateInfos() {
    std::vector<vk::PipelineShaderStageCreateInfo> stageCreateInfos;

    for (ShaderProgram& program : shaders) {
        stageCreateInfos.push_back(program.getCreateInfo());
    }

    return stageCreateInfos;
}
