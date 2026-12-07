
#ifndef VULKAN_PATHTRACER_RESOURCEMANAGER_H
#define VULKAN_PATHTRACER_RESOURCEMANAGER_H
#include <set>
#include <string>
#include <unordered_set>
#include <vector>
#include <vulkan/vulkan_core.h>

#include "../shader-pipeline/ShaderDescriptorSets.h"
#include "../raytracing/AccelerationStructureManager.h"
class StorageBufferManager;
class ShaderRegistry;
class ShaderDescriptorSets;
class RenderPassImageViewManager;
class TextureBufferManager;

namespace Resources {
    enum ResourceType {
        textureSampler,
        storageBuffer,
        accelerationStructure,
        storageImage,
        uniformBuffer
    };
}

namespace ImageOutputType {
    enum ResourceType {
        attachment,
        storageImage
    };
}

namespace BufferOutputType {
    enum ResourceType {
        uniformBuffer,
        storageBuffer
    };
}

struct InitInfo {
    void* initialData = nullptr;
    size_t size = 0;
};

struct ShaderBinding {
    std::string shaderId;
    DescriptorBinding binding;
    Resources::ResourceType resourceType;

};
struct ResourceInfo {
    std::string id;
    std::vector<ShaderBinding> shaderBindings;
    std::optional<ImageOutputType::ResourceType> imageOutputType;
    std::optional<BufferOutputType::ResourceType> bufferOutputType;
    bool dynamic = false;
    bool needsInit = false;
    std::optional<InitInfo> initInfo;
    bool needsResize = true;
    VkFormat format;
    int width;
    int height;
    int numAllocated = Config::maxFramesInFlight;
    std::string textureBufferId;
    bool isDepth = false;
    bool external = false;
};

struct TextureBufferBindingInfo {
    std::string id;
    std::vector<ShaderBinding> shaderBindings;

};

class ResourceManager {
    AccelerationStructureManager& accelStructureManager;

    RenderPassImageViewManager& imageViewManager;
    TextureBufferManager& textureBufferManager;
    StorageBufferManager& storageBufferManager;
    ShaderRegistry& shaderRegistry;
    std::vector<ResourceInfo> resources;
    std::unordered_set<std::string> textureBufferIds;
    std::unordered_map<std::string, TextureBufferBindingInfo> textureBuffers;




    public:
    ResourceManager(AccelerationStructureManager& accelStructureManager,
        RenderPassImageViewManager& imgViewManager, TextureBufferManager& textureBufferManager,
        StorageBufferManager& storageBufferManager,
        ShaderRegistry& shaderRegistry
        );
    void addResource(const ResourceInfo& info);

    void addBuffer(const std::string& id, std::vector<ShaderBinding>&& shaderBindings, void* data, uint32_t size, bool dynamic);

    void addBuffer(const std::string& id, std::vector<ShaderBinding>&& shaderBindings, bool dynamic);

    void addAccelerationStructure(std::vector<ShaderBinding>&& shaderBindings);

    void addImage(const std::string& id, std::vector<ShaderBinding>&& shaderBindings, const ImageOutputType::ResourceType&
                  imageOutputType, VkFormat format, int width, int height, int numAllocated);

    void addImage(const std::string& id, std::vector<ShaderBinding>&& shaderBindings, const ImageOutputType::ResourceType&
              imageOutputType, VkFormat format, int width, int height);

    void addExternalImage(std::vector<ShaderBinding>&& shaderBindings, const ImageOutputType::ResourceType& imageOutputType);

    void addTextureBuffers(const std::vector<TextureBufferBindingInfo>& infoList);

    void initDescriptorSets();

    BufferOutputType::ResourceType& getBufferOutputType(std::vector<ShaderBinding>& shaderBindings);

    void resizeResources(int numFramesSinceResize, int frameIndex, vk::raii::Device& device, int width, int height);

    DescriptorsInfo getDescriptorsInfo(const std::string& shaderId);

    void addTextureBufferImage(const std::string& id, const std::string& textureBufferId, VkFormat format, int width, int height);

    private:
    void addToDescriptorSet(ResourceInfo& info, std::optional<int> clampedFrameIndex, std::optional<int> frameIndex);
    void addTextureBuffersToDescriptorSet();



};



#endif //VULKAN_PATHTRACER_RESOURCEMANAGER_H
