
#ifndef VULKAN_PATHTRACER_STORAGEBUFFERMANAGER_H
#define VULKAN_PATHTRACER_STORAGEBUFFERMANAGER_H
#include <array>
#include <optional>
#include <unordered_map>
#include <vulkan/vulkan_raii.hpp>

#include "vk_mem_alloc.h"


class StorageBufferManager {
    std::array<std::unordered_map<std::string, VmaAllocation>, 3> storageBufferAllocations;
    std::array<std::unordered_map<std::string, vk::Buffer>, 3> storageBuffers;
    const VmaAllocator* allocator;
    vk::raii::Device* device;
    std::unordered_map<VkBuffer, void*> persistentStoragePointers;

    public:
    void registerStorageBuffer(const std::string& id, uint32_t size);

    void* getStoragePointer(const std::string& id, int frameIndex);
    vk::Buffer& getStorageBuffer(const std::string& id, int frameIndex);
    VmaAllocation& getStorageBufferAllocation(const std::string& id, int frameIndex);

    void cleanUp();


    StorageBufferManager(VmaAllocator* allocator, vk::raii::Device& device);
};


#endif //VULKAN_PATHTRACER_STORAGEBUFFERMANAGER_H
