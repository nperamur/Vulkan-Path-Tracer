

#include "StorageBufferManager.h"

#include <string>
#include <vulkan/vulkan_raii.hpp>

#include "../VulkanCommon.h"

StorageBufferManager::StorageBufferManager(VmaAllocator* allocator, vk::raii::Device &device) {
    this->allocator = allocator;
    this->device = &device;
}

void StorageBufferManager::registerStorageBuffer(const std::string& id, uint32_t size) {
    for (int i = 0; i < Config::maxFramesInFlight; i++) {
        VkBuffer buffer;
        VmaAllocation allocation;
        VkBufferCreateInfo bufferInfo{};
        bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
        bufferInfo.size = size;
        bufferInfo.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
        VmaAllocationCreateInfo allocInfo{};
        allocInfo.usage = VMA_MEMORY_USAGE_CPU_TO_GPU;
        allocInfo.flags = VMA_ALLOCATION_CREATE_MAPPED_BIT;
        VmaAllocationInfo resultInfo;
        vmaCreateBuffer(*allocator, &bufferInfo, &allocInfo, &buffer, &allocation, &resultInfo);
        persistentStoragePointers[buffer] = resultInfo.pMappedData;
        storageBuffers[i][id] = buffer;
        storageBufferAllocations[i][id] = allocation;
    }
}

void* StorageBufferManager::getStoragePointer(const std::string& id, int frameIndex) {
    return persistentStoragePointers[storageBuffers[frameIndex][id]];
}

vk::Buffer& StorageBufferManager::getStorageBuffer(const std::string& id, int frameIndex) {
    return storageBuffers[frameIndex][id];
}

VmaAllocation& StorageBufferManager::getStorageBufferAllocation(const std::string& id, int frameIndex) {
    return storageBufferAllocations[frameIndex][id];
}


void StorageBufferManager::cleanUp() {
    for (int i = 0; i < storageBuffers.size(); i++) {
        for (const auto& [key, value] : storageBuffers[i]) {
            vmaDestroyBuffer(*allocator, storageBuffers[i].at(key), storageBufferAllocations[i].at(key));
        }
    }
    persistentStoragePointers.clear();
}
