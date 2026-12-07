
#include "ResourceManager.h"

#include <ranges>

#include "../Application.h"
#include "../image-views/RenderPassImageViewManager.h"
#include "../image-views/TextureBufferManager.h"
#include "../shader-pipeline/ShaderRegistry.h"
#include "../ssbo/StorageBufferManager.h"
#include "../syncronization/BarrierManager.h"

ResourceManager::ResourceManager(AccelerationStructureManager &accelStructureManager,
                                 RenderPassImageViewManager &imgViewManager, TextureBufferManager &textureBufferManager,
                                 StorageBufferManager& storageBufferManager,
                                 ShaderRegistry& shaderRegistry) : accelStructureManager(accelStructureManager),
                                                                   imageViewManager(imgViewManager),
                                                                   textureBufferManager(textureBufferManager),
                                                                    storageBufferManager(storageBufferManager),
                                                                    shaderRegistry(shaderRegistry) {
}



void ResourceManager::addResource(const ResourceInfo& info) {
    if (info.imageOutputType == ImageOutputType::attachment && info.textureBufferId.empty() && !info.external) {
        imageViewManager.registerImage(info.id, info.format, info.width, info.height, info.numAllocated);
    } else if (!info.textureBufferId.empty()) {
        textureBufferManager.registerImage(info.id, info.textureBufferId, info.format, info.width, info.height);
    } else if (info.bufferOutputType == BufferOutputType::storageBuffer) {
        storageBufferManager.registerStorageBuffer(info.id, info.initInfo->size);
    }
    resources.push_back(info);

}

void ResourceManager::addBuffer(const std::string& id, std::vector<ShaderBinding>&& shaderBindings, void* data, uint32_t size, bool dynamic) {
    BufferOutputType::ResourceType bufferOutputType = getBufferOutputType(shaderBindings);
    addResource({
         .id = id,
         .shaderBindings = {std::move(shaderBindings)},
         .bufferOutputType = bufferOutputType,
         .dynamic = dynamic, .needsInit = true,
         .initInfo = InitInfo(data, size)
    });
}

void ResourceManager::addBuffer(const std::string& id, std::vector<ShaderBinding>&& shaderBindings, bool dynamic) {
    BufferOutputType::ResourceType bufferOutputType = getBufferOutputType(shaderBindings);
    addResource({
        .id = id,
        .shaderBindings = {std::move(shaderBindings)},
        .bufferOutputType = bufferOutputType,
        .dynamic = dynamic
   });
}

BufferOutputType::ResourceType& ResourceManager::getBufferOutputType(std::vector<ShaderBinding>& shaderBindings) {
    BufferOutputType::ResourceType bufferOutputType = BufferOutputType::storageBuffer;
    for (ShaderBinding& binding : shaderBindings) {
        if (binding.resourceType == Resources::uniformBuffer) {
            bufferOutputType = BufferOutputType::uniformBuffer;
            break;
        }
    }
    return bufferOutputType;
}




void ResourceManager::addAccelerationStructure(std::vector<ShaderBinding>&& shaderBindings) {
    addResource({
        .shaderBindings = shaderBindings,
        .needsInit = true
    });
}

void ResourceManager::addImage(const std::string& id, std::vector<ShaderBinding>&& shaderBindings,
                               const ImageOutputType::ResourceType& imageOutputType, VkFormat format, int width, int height, int numAllocated) {
    addResource({
        .id = id,
        .shaderBindings = std::move(shaderBindings),
        .imageOutputType = imageOutputType,
        .needsInit = false, .needsResize = true,
        .format = format, .width = width, .height = height, .numAllocated = numAllocated
    });
}



void ResourceManager::addImage(const std::string& id, std::vector<ShaderBinding>&& shaderBindings,
                               const ImageOutputType::ResourceType& imageOutputType,
                               VkFormat format, int width, int height) {

    addResource({
        .id = id,
        .shaderBindings = std::move(shaderBindings),
        .imageOutputType = imageOutputType,
        .needsInit = false, .needsResize = true,
        .format = format, .width = width, .height = height
    });
}

void ResourceManager::addExternalImage(std::vector<ShaderBinding>&& shaderBindings,
    const ImageOutputType::ResourceType& imageOutputType) {

    addResource({
        .id = "",
        .shaderBindings = std::move(shaderBindings),
        .imageOutputType = imageOutputType,
        .external = true
    });
}

void ResourceManager::addTextureBufferImage(const std::string& id, const std::string& textureBufferId,
                                            VkFormat format, int width, int height) {
    addResource({
        .id = id,
        .shaderBindings = {},
        .format = format, .width = width, .height = height, .textureBufferId = textureBufferId
    });
}


void ResourceManager::addToDescriptorSet(ResourceInfo &info, std::optional<int> clampedFrameIndex, std::optional<int> frameIndex) {
    std::sort(info.shaderBindings.begin(), info.shaderBindings.end(),
        [](const auto& a, const auto& b) {
        return a.resourceType == Resources::storageImage &&
               b.resourceType != Resources::storageImage;
    });
    for (auto& shaderBinding : info.shaderBindings) {
        ShaderDescriptorSets& descriptorSets = shaderRegistry.getShader(shaderBinding.shaderId)->getShaderDescriptorSets();
        for (int i = 0; i < ((clampedFrameIndex) ? 1 : info.numAllocated); i++) {
            switch (shaderBinding.resourceType) {
                case Resources::uniformBuffer:
                    if (info.initInfo.has_value()) {
                        descriptorSets.setUniform(shaderBinding.binding, info.initInfo->initialData, info.initInfo->size, clampedFrameIndex ? *frameIndex : i);
                    }
                    break;
                case Resources::textureSampler:
                    if (!textureBufferIds.contains(info.textureBufferId)) {
                        TextureView* textureView = nullptr;
                        switch (*info.imageOutputType) {
                            case ImageOutputType::attachment:
                                textureView = this->imageViewManager.getTextureView(info.id, clampedFrameIndex ? *clampedFrameIndex : i);
                                break;
                            case ImageOutputType::storageImage: {
                                bool foundStorageImage = false;
                                for (auto& binding : info.shaderBindings) {
                                    if (binding.resourceType == Resources::storageImage) {
                                        ShaderDescriptorSets& storageImageDescriptorSets = shaderRegistry.getShader(binding.shaderId)->getShaderDescriptorSets();
                                        TextureView& storageTextureView = storageImageDescriptorSets.getStorageTextureView(info.id, *frameIndex);
                                        textureView = &storageTextureView;
                                        foundStorageImage = true;
                                        break;
                                    }
                                }
                                if (foundStorageImage) {
                                    break;
                                }
                                throw std::exception("Cannot find storage image");
                            } default:
                                throw std::exception("Cannot find storage image");

                        }
                        descriptorSets.setTextureSampler(shaderBinding.binding, *textureView, info.isDepth ?
                                                vk::ImageLayout::eDepthAttachmentStencilReadOnlyOptimal : vk::ImageLayout::eShaderReadOnlyOptimal, clampedFrameIndex ? *frameIndex : i);

                    }
                    break;
                case Resources::storageBuffer:
                    if (info.initInfo.has_value()) {
                        int index = clampedFrameIndex ? *frameIndex : i;
                        descriptorSets.setStorageBuffer(
                            shaderBinding.binding, info.initInfo->initialData,
                            storageBufferManager.getStorageBuffer(info.id, index),
                            storageBufferManager.getStorageBufferAllocation(info.id, index),
                             storageBufferManager.getStoragePointer(info.id, index),
                                info.initInfo->size, clampedFrameIndex ? *frameIndex : i);
                    }
                    break;
                case Resources::accelerationStructure:
                    descriptorSets.setAccelerationStructure(RTShaderSlots::accelerationStructure, accelStructureManager.getTLASData().handle, clampedFrameIndex ? *frameIndex : i);
                    break;
                case Resources::storageImage:
                    descriptorSets.setStorageImage(shaderBinding.binding, info.width, info.height, clampedFrameIndex ? *frameIndex : i, info.id);
                    break;
            }
        }
    }

}

void ResourceManager::addTextureBuffersToDescriptorSet() {
    for (int i = 0; i < Config::maxFramesInFlight; i++) {
        for (auto& [id, textureBuffer] : textureBuffers) {
            std::vector<TextureView>& textureViews = textureBufferManager.getTextureViews(textureBuffer.id);
            if (!textureViews.empty()) {
                for (auto& shaderBinding : textureBuffer.shaderBindings) {
                    ShaderDescriptorSets& descriptorSets = shaderRegistry.getShader(shaderBinding.shaderId)->getShaderDescriptorSets();
                    descriptorSets.setTextureBuffer(shaderBinding.binding, textureViews, vk::ImageLayout::eShaderReadOnlyOptimal, i);
                }
            }
        }
    }

}

void ResourceManager::resizeResources(int numFramesSinceResize, int frameIndex, vk::raii::Device& device, int width, int height) {
    if (numFramesSinceResize == 0) {
        device.waitIdle();
        Application::get()->resetAllCommandBuffers();
        for (auto& resource : resources) {
            resource.width = width;
            resource.height = height;
            if (resource.imageOutputType == ImageOutputType::attachment && !resource.external) {
                this->imageViewManager.resizeImage(resource.id, resource.width, resource.height, resource.numAllocated);
            }
        }
    }


    if (numFramesSinceResize < Config::maxFramesInFlight) {
        for (auto& resource : resources) {
            if (resource.needsResize && resource.imageOutputType && !resource.external) {
                addToDescriptorSet(resource, std::min(frameIndex, resource.numAllocated - 1), frameIndex);
            }
        }
    }
}


void ResourceManager::addTextureBuffers(const std::vector<TextureBufferBindingInfo>& infoList) {
    for (auto& info : infoList) {
        textureBufferManager.registerTextureBuffer(info.id);
        textureBufferIds.insert(info.id);
        textureBuffers[info.id] = info;
    }
}

void ResourceManager::initDescriptorSets() {
    addTextureBuffersToDescriptorSet();
    for (auto& resource : resources) {
        if (resource.needsInit) {
            addToDescriptorSet(resource, std::nullopt, std::nullopt);
        }
    }
}


DescriptorsInfo ResourceManager::getDescriptorsInfo(const std::string& shaderId) {
    DescriptorsInfo descriptorsInfo = {};
    std::unordered_map<std::string, TextureBufferInfo> textureBuffersInfoMap;

    std::unordered_set<std::string> usedTextureBufferIds;


    for (int i = 0; i < resources.size(); i++) {
        bool containsShaderId = false;
        for (auto& shaderBinding : resources[i].shaderBindings) {
            if (shaderBinding.shaderId == shaderId) {
                containsShaderId = true;
            }
        }
        if (containsShaderId) {
            DescriptorLayoutDesc* set = nullptr;
            if (resources[i].dynamic) {
                set = &descriptorsInfo.dynamicData;
            } else {
                set = &descriptorsInfo.staticData;
            }

            for (ShaderBinding& shaderBinding : resources[i].shaderBindings) {
                if (shaderBinding.shaderId == shaderId) {
                    switch (shaderBinding.resourceType) {
                        case Resources::accelerationStructure:
                            set->numAccelerationStructures++;
                            break;
                        case Resources::textureSampler:
                            set->numTextureSamplers++;
                            break;
                        case Resources::storageBuffer:
                            set->numStorageBuffers++;
                            break;
                        case Resources::storageImage:
                            set->numStorageImages++;
                            break;
                        case Resources::uniformBuffer:
                            set->numUBOs++;
                            break;
                        default:
                            break;

                    }
                }

            }

        }
    }
    for (auto& [textureBufferId, textureBuffer] : textureBuffers) {
        for (ShaderBinding& binding : textureBuffer.shaderBindings) {
            if (binding.shaderId == shaderId) {
                usedTextureBufferIds.insert(textureBufferId);
                break;
            }
        }
    }
    for (auto& id : usedTextureBufferIds) {
        std::vector<TextureView>& textureViews = textureBufferManager.getTextureViews(id);
        int numTextureViews = textureViews.size();
        textureBuffersInfoMap[id] = TextureBufferInfo(numTextureViews > 0 ? numTextureViews : 1);
    }
    std::vector<TextureBufferInfo> staticTextureBuffersInfo;
    for (auto& [id, info] : textureBuffersInfoMap) {
        if (info.numTextures == 0) {
            info.numTextures = 1;
        }
        staticTextureBuffersInfo.push_back(info);
    }


    descriptorsInfo.staticData.textureBuffersInfo = staticTextureBuffersInfo;
    return std::move(descriptorsInfo);


}







