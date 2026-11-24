

#include "Shader.h"

Shader::Shader(std::unique_ptr<ShaderPipeline> shaderPipeline, DescriptorsInfo desc) {

    this->shaderDescriptorSets = ShaderDescriptorSets(shaderPipeline->getDevice(),
                shaderPipeline->getAllocator(), desc);
    shaderDescriptorSets->setUpDescriptors(shaderPipeline->getShaderStageFlags());
    shaderPipeline->setUpPipeline(shaderDescriptorSets->getDescriptorSetLayouts());
    this->shaderPipeline = std::move(shaderPipeline);
}

void Shader::reload() {
    shaderPipeline->cleanUp();
    shaderPipeline = shaderPipeline->clone();
    shaderPipeline->setUpPipeline(shaderDescriptorSets->getDescriptorSetLayouts());
}

void Shader::cleanUp() {
    shaderDescriptorSets->cleanUp();
    shaderPipeline->cleanUp();
}

std::string Shader::getIdentifier() {
    return shaderPipeline->getIdentifier();
}

std::unique_ptr<ShaderPipeline> & Shader::getShaderPipeline() {
    return shaderPipeline;
}

ShaderDescriptorSets& Shader::getShaderDescriptorSets() {
    return *shaderDescriptorSets;
}

void Shader::bind(vk::raii::CommandBuffer &cmd, int frameIndex) {
    shaderPipeline->bind(cmd, shaderDescriptorSets->getDescriptorSets(), frameIndex);
}
