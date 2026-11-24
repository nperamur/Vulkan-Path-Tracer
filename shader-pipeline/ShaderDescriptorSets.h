

#ifndef VULKAN_PATHTRACER_SHADERDESCRIPTORSET_H
#define VULKAN_PATHTRACER_SHADERDESCRIPTORSET_H
#include <string>
#include <unordered_map>
#include <vector>
#include "ShaderProgram.h"
#include <vulkan/vulkan.hpp>
#include <vulkan/vulkan_raii.hpp>
#include "vk_mem_alloc.h"
#include "../VulkanCommon.h"


struct AccelerationStructureData;



struct TextureView {
    vk::ImageView imageView;
    std::optional<vk::raii::Sampler> sampler;
};


struct TextureBufferInfo {
    uint32_t numTextures;
};

struct DescriptorLayoutDesc {
    uint32_t numUBOs;
    uint32_t numTextureSamplers;
    uint32_t numAccelerationStructures;
    uint32_t numStorageImages;
    uint32_t numStorageBuffers;
    std::vector<TextureBufferInfo> textureBuffersInfo;
};
struct DescriptorsInfo {
    DescriptorLayoutDesc staticData;
    DescriptorLayoutDesc dynamicData;
};

struct Image {
    VkImage image{};
    VmaAllocation allocation{};

    vk::raii::ImageView imageView;
    vk::raii::Sampler sampler;

    std::string identifier{};
    VkFormat format{};
    int frameIndex{};
    int numAllocated = 0;
    VkImage& getImage() { return image; }
    vk::raii::ImageView& getImageView() { return imageView; }
};

struct ImageReference {
    vk::raii::ImageView& imageView;
    VkImage image{};

    ImageReference(VkImage img, vk::raii::ImageView& view)
        : image(img), imageView(view) {}

    VkImage& getImage() { return image; }
    vk::raii::ImageView& getImageView() { return imageView; }
};

template<class T>
concept ImageHandleProvider = requires(T t) {
    { t.getImage() } -> std::same_as<VkImage&>;
    { t.getImageView() } -> std::same_as<vk::raii::ImageView&>;
};

template<ImageHandleProvider T>
void useImage(T& img) {
    auto& image = img.getImage();
    auto& view = img.getImageView();
}
class ShaderDescriptorSets {
    private:
    std::optional<vk::raii::DescriptorPool> descriptorPool;
    std::array<std::vector<vk::raii::DescriptorSet>, 3> descriptorSets;
    std::optional<vk::raii::DescriptorSetLayout> onceAddedLayout;
    std::optional<vk::raii::DescriptorSetLayout> perFrameLayout;
    std::vector<vk::DescriptorSetLayout> layouts;
    std::array<std::unordered_map<DescriptorBinding, VmaAllocation, DescriptorKeyHash>, 3> uboAllocations;
    std::array<std::unordered_map<DescriptorBinding, vk::Buffer, DescriptorKeyHash>, 3> uboBuffers;
    std::array<std::unordered_map<DescriptorBinding, VmaAllocation, DescriptorKeyHash>, 3> storageBufferAllocations;
    std::array<std::unordered_map<DescriptorBinding, vk::Buffer, DescriptorKeyHash>, 3> storageBuffers;
    DescriptorsInfo desc = {};
    std::unordered_map<VkBuffer, void*> persistentUBOPointers;
    std::unordered_map<VkBuffer, void*> persistentStoragePointers;
    std::vector<Image> storageImages;

    std::unordered_map<std::string, std::array<TextureView, Config::maxFramesInFlight>> textureViews;


    vk::raii::Device* device;

    VmaAllocator* allocator;


    public:
    ShaderDescriptorSets(vk::raii::Device &device,  VmaAllocator &allocator,
                   DescriptorsInfo desc);

    void setUniform(DescriptorBinding descriptorBinding, void *data, uint32_t size, int frameIndex);

    void setStorageBuffer(DescriptorBinding descriptorBinding, void *data, uint32_t size, int frameIndex);

    void setStorageImage(DescriptorBinding descriptorBinding, int width, int height, int frameIndex,
                         std::string identifier);

    void setTextureSampler(DescriptorBinding descriptorBinding, TextureView &image, vk::ImageLayout imageLayout,
                           int frameIndex) const;

    void setTextureBuffer(DescriptorBinding descriptorBinding, std::vector<TextureView> &images,
                          vk::ImageLayout imageLayout, int frameIndex) const;

    const std::vector<Image> &getStorageImages() const;

    void setAccelerationStructure(DescriptorBinding descriptorBinding, vk::raii::AccelerationStructureKHR& tlasHandle,  int frameIndex);


    Image &getStorageImage(std::string identifier, int frameIndex);

    void setUpDescriptors(vk::ShaderStageFlags shaderStageFlags);

    TextureView& getStorageTextureView(std::string id, int frameIndex);

    std::array<std::vector<vk::raii::DescriptorSet>, 3>& getDescriptorSets();

    std::vector<vk::DescriptorSetLayout>& getDescriptorSetLayouts();

    vk::DescriptorSetLayoutCreateInfo getDescriptorSetCreateInfo(DescriptorLayoutDesc desc,
                                                                 std::vector<vk::DescriptorSetLayoutBinding> &bindings, vk::ShaderStageFlags shaderStageFlags);

    vk::Buffer& getUniformBuffer(DescriptorBinding binding, int frameIndex);
    vk::Buffer& getStorageBuffer(DescriptorBinding binding, int frameIndex);

    void cleanUp();
};



#endif //VULKAN_PATHTRACER_SHADERDESCRIPTORSET_H
