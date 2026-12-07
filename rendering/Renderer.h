#ifndef VULKAN_TEST_RENDERER_H
#define VULKAN_TEST_RENDERER_H
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#define GLM_ENABLE_EXPERIMENTAL

#include <complex.h>

#include "../Loader.h"
#include "vk_mem_alloc.h"
#include "glm/fwd.hpp"
#include "glm/glm.hpp"
#include "glm/ext/matrix_transform.hpp"
#include "../shader-pipeline/RaytracingShaderPipeline.h"
#include "../raytracing/AccelerationStructureManager.h"
#include "../VulkanCommon.h"
#include "../image-views/RenderPassImageViewManager.h"
#include "../scene/SceneManager.h"
#include "RenderGraph.h"
#include "ResourceManager.h"
#include "../shader-pipeline/ShaderDescriptorSets.h"
#include "../image-views/TextureBufferManager.h"
#include "../syncronization/BarrierManager.h"
#include "../shader-pipeline/ShaderRegistry.h"
#include "../ssbo/StorageBufferManager.h"
#define ID(name, str) inline constexpr const char* name = str;


class ShaderPair;


namespace Shaders {
    ID(forwardPass, "forwardPass")
    ID(raytracing, "raytracing")
    ID(combineShader, "combineShader")
    ID(toneMapping, "tonemapping")
    ID(luminancePass, "luminancePass")
    ID(autoexposurePass, "autoexposurePass");
}

namespace StorageImages {
    ID(raytracingOutput, "raytracingOutput")
}

namespace RenderPassImages {
    ID(baseForwardPass, "baseForwardPass")
    ID(historyBuffer, "historyBuffer")
    ID(blendOutput, "blendOutput")
    ID(visibilityBuffer, "visibilityBuffer")
    ID(normalBuffer, "normals")
}

namespace TextureBuffers {
    ID(baseColor, "baseColor")
    ID(normalMap, "normalMap")
    ID(metallicRoughnessMap, "metallicRoughnessMap")
}

namespace StorageBuffers {
    ID(materialsBuffer, "materialsBuffer");
    ID(triangleCdfBuffer, "triangleCdfBuffer");
    ID(lightCdfBuffer, "lightCdfBuffer");
    ID(emissiveVerticesBuffer, "emissiveVerticesBuffer");
    ID(lightDataBuffer, "lightDataBuffer");
    ID(histogram, "histogram");
    ID(exposureValue, "exposureValue");
    ID(lightUBO, "lightUBO");
}

namespace UniformBuffers {
    ID(lightUBO, "lightUbo");
    ID(inverseViewProj, "inverseViewProj");
}

struct InverseViewProj {
    alignas(16) glm::mat4 inverseView;
    alignas(16) glm::mat4 inverseProj;
};



constexpr int NUM_WORKGROUP_THREADS = 16;
constexpr int NUM_HISTOGRAM_BINS = 256;

class Renderer {
    ShaderRegistry* shaderRegistry;
    vk::raii::Device* device;
    VmaAllocator* allocator;
    std::optional<BarrierManager> barrierManager;

    // VkBuffer instanceBuffer;
    // VmaAllocation instanceAllocation;
    std::optional<AbstractRenderPassImage> historyRenderPassImage;

    const vk::Format* swapChainImageFormat;
    const vk::Extent2D* swapChainExtent;

    std::optional<SceneManager> sceneManager;

    std::vector<Material> materials;

    std::optional<vk::RenderingInfo> renderingInfo;
    DirectionalLight light;
    Loader loader;

    MVP mvp;
    RenderGraph renderGraph;
    std::optional<ResourceManager> resourceManager;
    // Geometry geometry;

    std::array<TextureView, Config::maxFramesInFlight> depthTextureViews;
    std::array<TextureView, Config::maxFramesInFlight> rtTextureViews;

    InverseViewProj inverseViewProj;

    std::optional<AccelerationStructureManager> accelStructureManager;

    std::optional<RenderPassImageViewManager> imageViewManager;
    std::optional<TextureBufferManager> textureBufferManager;
    std::optional<StorageBufferManager> storageBufferManager;


    Model screenQuad;


    public:

    Renderer(ShaderRegistry &shaderPipelineRegistry, vk::raii::Device &device, vk::Format &swapChainImageFormat, vk::Extent2D& swapChainExtent, vk::raii::PhysicalDevice& physicalDevice, VmaAllocator* allocator);

    void render(vk::raii::CommandBuffer &commandBuffer, vk::raii::ImageView &swapChainImageView, vk::raii::ImageView &depthImageView, vk::Image
                &, VkImage depthImage, int frameIndex);

    void cleanUp();
    void reloadShaders();


private:
    void renderModel(vk::raii::CommandBuffer &commandBuffer, Model &model, int instanceIndex, vk::Viewport viewport, vk::Rect2D rect2D);
    void resizeImageViews(ShaderDescriptorSets& rtDescriptorSets, vk::raii::ImageView& depthImageView, int width, int height, int frameIndex);
    static glm::mat4 createProjectionMatrix();
    void traceRays(vk::raii::CommandBuffer &commandBuffer, vk::Viewport viewport, vk::Rect2D rect2D, int width, int height, int depth);
    void initScreenQuad(vk::raii::PhysicalDevice& physicalDevice);
    void dispatchCompute(vk::raii::CommandBuffer &commandBuffer, int width, int height);

    int calculateGroupCount(float resolution);

};



#endif //VULKAN_TEST_RENDERER_H
