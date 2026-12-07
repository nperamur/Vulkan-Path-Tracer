

#ifndef VULKAN_PATHTRACER_GLTFLOADER_H
#define VULKAN_PATHTRACER_GLTFLOADER_H
#include <fastgltf/core.hpp>
#include <fastgltf/types.hpp>
#include <fastgltf/tools.hpp>
#include "Entity.h"
#include "Loader.h"
#include <glm/gtc/type_ptr.hpp>

#include "VulkanCommon.h"
#include "image-views/TextureBufferManager.h"
#include "rendering/ResourceManager.h"

class GLTFLoader {

    TextureBufferManager& textureBufferManager;
    ResourceManager& resourceManager;
    long imageCounter = 0;

    public:

    GLTFLoader(TextureBufferManager& textureBufferManager, ResourceManager& resourceManager);
    std::vector<Entity> load(std::string name, Loader& loader, vk::raii::Device& device, vk::raii::PhysicalDevice& physicalDevice, MVP& mvp, float
                             albedoMultiplier, float lightMultiplier, bool alphaSquared, std::vector<float>& emissiveVertices, std::vector<LightData
                             >& lightData);

    private:

    void processNodes(fastgltf::Asset& gltf, std::vector<Entity>& entities, const fastgltf::pmr::MaybeSmallVector<unsigned long long>&
                      nodeIndices, glm::mat4 parentTransform, std::string name, Loader& loader, vk::raii::Device& device, vk::raii::
                      PhysicalDevice& physicalDevice, MVP& mvp, float albedoMultiplier, float lightMultiplier, bool alphaSquared, std::vector
                      <float>& emissiveVertices, std::vector<LightData>& lightData);


    void uploadTexture(fastgltf::Image image, std::string textureBuffer, fastgltf::Asset &gltf, std::string name, vk::raii::Device &device, int* textureIndexPtr, VkFormat format);


    void generateFlatNormals(const std::vector<float>& vertices, const std::vector<uint32_t>& indices,
                             std::vector<float>* flatNormals);
};









#endif //VULKAN_PATHTRACER_GLTFLOADER_H
