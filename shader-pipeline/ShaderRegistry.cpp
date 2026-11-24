

#include "ShaderRegistry.h"

#include "ShaderRegistry.h"

void ShaderRegistry::registerShader(std::unique_ptr<Shader> shader) {
    shaders[shader->getIdentifier()] = std::move(shader);
}

const std::unique_ptr<Shader>& ShaderRegistry::getShader(std::string id) const {
    return shaders.at(id);
}

void ShaderRegistry::reloadAll()
{
    for (auto& shader : shaders) {
       shader.second->reload();
    }

}


void ShaderRegistry::cleanUp() {
    for (const auto& ptr : shaders) {
        ptr.second->cleanUp();
    }
}

