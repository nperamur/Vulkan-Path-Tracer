

#ifndef VULKAN_PATHTRACER_COMPUTESHADERPIPELINE_H
#define VULKAN_PATHTRACER_COMPUTESHADERPIPELINE_H
#include "ShaderPipeline.h"


class ComputeShaderPipeline : public ShaderPipeline {
public:
    std::optional<vk::raii::PipelineLayout> computePipelineLayout;
    std::optional<vk::raii::Pipeline> computeGraphicsPipeline;

    ComputeShaderPipeline(std::string string, vk::raii::Device &device,
                          VmaAllocator &allocator);

    vk::raii::PipelineLayout& getPipelineLayout() override;

    void bind(vk::raii::CommandBuffer &cmd, std::array<std::vector<vk::raii::DescriptorSet>, 3>& descriptorSets, int frameIndex) override;
    void setUpPipeline(std::vector<vk::DescriptorSetLayout> descSetLayout) override;
    std::unique_ptr<ShaderPipeline> clone() override;
    vk::ShaderStageFlags getShaderStageFlags() override;




};

#endif //VULKAN_PATHTRACER_COMPUTESHADERPIPELINE_H
