
#ifndef VULKAN_PATHTRACER_SHADERREGISTRY_H
#define VULKAN_PATHTRACER_SHADERREGISTRY_H
#include <memory>
#include <string>
#include <unordered_map>

#include "Shader.h"


class ShaderRegistry {
    std::unordered_map<std::string, std::unique_ptr<Shader>> shaders;

    public:

    void registerShader(std::unique_ptr<Shader> shader);

    const std::unique_ptr<Shader> &getShader(std::string id) const;

    void reloadAll();

    void cleanUp();
};




#endif //VULKAN_PATHTRACER_SHADERREGISTRY_H
