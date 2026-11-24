
#ifndef VULKAN_PATHTRACER_RENDERSETUP_H
#define VULKAN_PATHTRACER_RENDERSETUP_H
#include <vulkan/vulkan_raii.hpp>

#include "ResourceManager.h"
#include "vk_mem_alloc.h"


class SceneManager;

class RenderSetup {
    public:
    static void setUpDescriptorSets(vk::raii::Device& device, vk::raii::PhysicalDevice& physicalDevice, ResourceManager& resourceManager, SceneManager&
                                    sceneManager, VmaAllocator* allocator, ShaderRegistry& shaderRegistry, std::vector<Material>& materials, vk::Format&
                                    swapChainImageFormat);
        static void registerImageViews(ResourceManager& resourceManager);
    private:
        static void registerShaders(VmaAllocator* allocator, vk::raii::PhysicalDevice& physicalDevice, ResourceManager& resourceManager, ShaderRegistry&
                                    shaderRegistry, vk::raii::Device& device, vk::Format& swapChainImageFormat, std::vector<Material>& materials);

};


#endif //VULKAN_PATHTRACER_RENDERSETUP_H
