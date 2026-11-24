

#ifndef VULKAN_PATHTRACER_SHADER_H
#define VULKAN_PATHTRACER_SHADER_H
#include "ShaderDescriptorSets.h"
#include "ShaderPair.h"


class Shader {
    std::optional<ShaderDescriptorSets> shaderDescriptorSets;
    std::unique_ptr<ShaderPipeline> shaderPipeline;

    public:
        Shader(std::unique_ptr<ShaderPipeline> shaderPipeline, DescriptorsInfo desc);
        void reload();
        void cleanUp();

        std::string getIdentifier();

        std::unique_ptr<ShaderPipeline>& getShaderPipeline();
        ShaderDescriptorSets& getShaderDescriptorSets();

        void bind(vk::raii::CommandBuffer& cmd, int frameIndex);
};



#endif //VULKAN_PATHTRACER_SHADER_H
