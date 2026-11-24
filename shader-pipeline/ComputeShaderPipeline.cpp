

#include "ComputeShaderPipeline.h"

#include "Shader.h"

ComputeShaderPipeline::ComputeShaderPipeline(std::string string, vk::raii::Device &device, VmaAllocator&allocator) : ShaderPipeline(string, device, allocator) {
    ShaderProgram compute(string + ".comp.spv", &device, vk::ShaderStageFlagBits::eCompute);
    shaders.push_back(std::move(compute));



}

vk::raii::PipelineLayout & ComputeShaderPipeline::getPipelineLayout() {
    return *computePipelineLayout;
}

void ComputeShaderPipeline::bind(vk::raii::CommandBuffer &commandBuffer, std::array<std::vector<vk::raii::DescriptorSet>, 3>& descriptorSets, int frameIndex) {
    commandBuffer.bindPipeline(vk::PipelineBindPoint::eCompute, *computeGraphicsPipeline);

    std::vector<uint32_t> offsets(0, 0);
    std::vector<vk::DescriptorSet> rawSets;
    rawSets.reserve(descriptorSets[frameIndex].size());

    for (const auto& set : descriptorSets[frameIndex]) {
        rawSets.push_back(*set);
    }
    commandBuffer.bindDescriptorSets(vk::PipelineBindPoint::eCompute, *computePipelineLayout, 0, rawSets, offsets);
}


void ComputeShaderPipeline::setUpPipeline(std::vector<vk::DescriptorSetLayout> descSetLayouts) {
    std::vector<vk::PipelineShaderStageCreateInfo> info = getStageCreateInfos();

    uint32_t count = descSetLayouts.size();

    vk::PushConstantRange pushRange(
        vk::ShaderStageFlagBits::eCompute,
        0,
        sizeof(uint32_t)
    );

    vk::PipelineLayoutCreateInfo layoutInfo({}, count, descSetLayouts.data(), 1, &pushRange);

    computePipelineLayout.emplace(*device, layoutInfo);

    vk::ComputePipelineCreateInfo computePipelineCreateInfo(
        {},
        info.at(0),
        *computePipelineLayout,
        nullptr,
        {}


    );

    auto result = device->createComputePipeline(
        VK_NULL_HANDLE,
        computePipelineCreateInfo

    );

    computeGraphicsPipeline = std::move(result);


}

vk::ShaderStageFlags ComputeShaderPipeline::getShaderStageFlags() {
    return vk::ShaderStageFlagBits::eCompute;
}



std::unique_ptr<ShaderPipeline> ComputeShaderPipeline::clone() {
    return std::make_unique<ComputeShaderPipeline>(this->identifier, *device, *allocator);
}

