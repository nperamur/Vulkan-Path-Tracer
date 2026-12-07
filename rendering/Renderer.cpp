

#include "RenderSetup.h"
#include "../Application.h"
#include "../GLTFLoader.h"
#include "../Loader.h"
#include "../ModelLoader.h"
#include "GLFW/glfw3.h"
#include "glm/fwd.hpp"
#include "glm/vec4.hpp"
#include "glm/glm.hpp"
#include "glm/ext/matrix_clip_space.hpp"
#include "glm/ext/matrix_transform.hpp"
#include "glm/gtx/dual_quaternion.hpp"
#include "../shader-pipeline/RaytracingShaderPipeline.h"
#include "../shader-pipeline/ComputeShaderPipeline.h"

int numFramesSinceResize = 0;


static void framebufferResizeCallback(GLFWwindow* window, int width, int height) {
    numFramesSinceResize = 0;
}

Renderer::Renderer(ShaderRegistry &shaderRegistry, vk::raii::Device& device, vk::Format& swapChainImageFormat,
                   vk::Extent2D& swapChainExtent, vk::raii::PhysicalDevice& physicalDevice, VmaAllocator* allocator) {
    this->shaderRegistry = &shaderRegistry;
    this->swapChainImageFormat = &swapChainImageFormat;
    this->swapChainExtent = &swapChainExtent;
    this->device = &device;
    this->allocator = allocator;
    this->mvp = {.transformation = glm::mat4(1.0f), .view = Application::get()->getCamera().createViewMatrix(), .projection = createProjectionMatrix()};
    this->inverseViewProj = {.inverseView = glm::inverse(Application::get()->getCamera().createViewMatrix()), .inverseProj = glm::inverse(createProjectionMatrix())};
    this->imageViewManager.emplace(allocator, device);
    this->textureBufferManager.emplace(allocator, device);
    this->storageBufferManager.emplace(allocator, device);
    this->barrierManager.emplace();
    light.position = glm::vec4(500.0, 860.0, 300.0, 1.0);
    glfwSetFramebufferSizeCallback(Application::get()->getWindow(), framebufferResizeCallback);

    this->accelStructureManager = AccelerationStructureManager(device, physicalDevice, &*allocator);

    this->resourceManager.emplace(*accelStructureManager, *imageViewManager, *textureBufferManager, *storageBufferManager, shaderRegistry);

    GLTFLoader gltfLoader(textureBufferManager.value(), resourceManager.value());
    sceneManager.emplace(loader, device, physicalDevice, mvp, light, gltfLoader);

    materials = sceneManager->getAllMaterials();
    accelStructureManager->build(sceneManager->getEntities(), mvp);

    RenderSetup::registerImageViews(*resourceManager);
    Image* historyImage = &(this->imageViewManager->getImage(RenderPassImages::historyBuffer, 0));
    historyRenderPassImage.emplace(renderGraph.colorAttachment(*historyImage));
    //raytracing

    RenderSetup::setUpDescriptorSets(device, physicalDevice, *resourceManager, *sceneManager, allocator,
                                     shaderRegistry, materials, swapChainImageFormat);

    initScreenQuad(physicalDevice);

}



void Renderer::render(vk::raii::CommandBuffer &commandBuffer, vk::raii::ImageView &swapChainImageView, vk::raii::ImageView &depthImageView, vk::Image &swapChainImage, VkImage depthImage, int frameIndex) {
    //TODO: add secondary command buffer support later
    light.playerPos = glm::vec4(Application::get()->getCamera().getPos(), 1);

    Shader* rtShader = shaderRegistry->getShader(Shaders::raytracing).get();
    Shader* forwardPassShader = shaderRegistry->getShader(Shaders::forwardPass).get();
    Shader* combineShader = shaderRegistry->getShader(Shaders::combineShader).get();
    Shader* toneMappingShader = shaderRegistry->getShader(Shaders::toneMapping).get();
    Shader* luminancePassShader = shaderRegistry->getShader(Shaders::luminancePass).get();
    Shader* autoexposureShader = shaderRegistry->getShader(Shaders::autoexposurePass).get();

    int width, height;
    glfwGetFramebufferSize(Application::get()->getWindow(), &width, &height);
    resizeImageViews(rtShader->getShaderDescriptorSets(),
         depthImageView, width, height, frameIndex);


    Image* baseForwardPassImage = &(this->imageViewManager->getImage(RenderPassImages::baseForwardPass, frameIndex));
    Image* blendOutputImage = &(this->imageViewManager->getImage(RenderPassImages::blendOutput, frameIndex));
    Image* visibilityBuffer = &(this->imageViewManager)->getImage(RenderPassImages::visibilityBuffer, frameIndex);
    // Image* normalBuffer = &(this->imageViewManager)->getImage(RenderPassImages::normalBuffer, frameIndex);
    // std::vector<std::reference_wrapper<Image>> historyImages;
    // for (int i = 0; i < Config::maxFramesInFlight; i++) {
    //     historyImages.push_back((this->imageViewManager->getImage(RenderPassImages::historyBuffer, frameIndex)));
    // }

    mvp.projection = createProjectionMatrix();
    vk::Rect2D rect2D({0, 0}, *swapChainExtent);
    vk::Viewport viewport(
        0.0f, 0.0f, (float)swapChainExtent->width,
        (float)swapChainExtent->height, 0.0f, 1.0f
    );
    vk::CommandBufferBeginInfo beginInfo({}, nullptr);
    commandBuffer.begin(beginInfo);

    //vk::ImageSubresourceRange range(vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1);
    // commandBuffer.clearColorImage(rtShaderPipeline->getStorageImage(StorageImages::raytracingOutput, frameIndex).image, vk::ImageLayout::eTransferDstOptimal, {0.0f, 0.0f, 0.0f, 1.0f},
    //                 range);


    if (mvp.view != Application::get()->getCamera().createViewMatrix()) {
        light.frameCount = 0;
    }

    mvp.view = Application::get()->getCamera().createViewMatrix();
    float time = glfwGetTime();

    struct ForwardPassUBO { glm::vec4 color; };
    ForwardPassUBO data;
    data.color = glm::vec4(std::sin(time * 1.0f) * 0.5f + 0.5f, std::sin(time * 1.3f) * 0.5f + 0.5f, std::sin(time * 1.7f) * 0.5f + 0.5f, 1.0f);
    glm::dmat4 dProj = mvp.projection;
    glm::dmat4 dView = mvp.view;
    inverseViewProj.inverseProj = glm::inverse(dProj);
    inverseViewProj.inverseView = glm::inverse(dView);


    //forwardPassShader->setUniform(ForwardPassShaderSlots::forwardPassUBO, &data, sizeof(data), frameIndex);
    rtShader->getShaderDescriptorSets().setUniform(RTShaderSlots::lightUBO, &light, sizeof(light), frameIndex);
    rtShader->getShaderDescriptorSets().setUniform(RTShaderSlots::inverseViewProj, &inverseViewProj, sizeof(inverseViewProj), frameIndex);
    //combineShaders->setUniform(CombineShaderSlots::lightUBO, &light, sizeof(light), frameIndex);
    //
    barrierManager->begin();
    // barrierManager->transition(combineShaders->getUniformBuffer({.set = 1, .binding = 0}, frameIndex),
    //  sizeof(light),  ResourceStage::hostStage | ResourceAccess::write | ResourceType::ubo,
    //  ResourceAccess::read | ResourceType::ubo | ResourceStage::fragmentShader);
    barrierManager->transition(rtShader->getShaderDescriptorSets().getUniformBuffer(RTShaderSlots::lightUBO, frameIndex),
     sizeof(light),  ResourceStage::hostStage | ResourceAccess::write | ResourceType::ubo,
     ResourceAccess::read | ResourceType::ubo | ResourceStage::raytracing);
    barrierManager->commit(commandBuffer);
    // Render Graph Stuff...
    uint32_t index = 0;

    commandBuffer.pushConstants2({rtShader->getShaderPipeline()->getPipelineLayout(), vk::ShaderStageFlagBits::eRaygenKHR, 0, sizeof(uint32_t), &light.frameCount});
    commandBuffer.pushConstants2({combineShader->getShaderPipeline()->getPipelineLayout(), vk::ShaderStageFlagBits::eFragment | vk::ShaderStageFlagBits::eVertex, 0, sizeof(uint32_t), &light.frameCount});

    renderGraph.initCallbacks([&](Model& model)
        { renderModel(commandBuffer, model, index, viewport, rect2D); index++; },
        [&]() {
            traceRays(commandBuffer, viewport, rect2D, width, height, 1);
        },
 [&](int widthPixels, int heightPixels) {dispatchCompute(commandBuffer, widthPixels != 0 ? widthPixels : width,
                                                        heightPixels != 0 ? heightPixels : height); },
        [this, &commandBuffer, &forwardPassShader, &rtShader, frameIndex]() {
            commandBuffer.pushConstants2({ forwardPassShader->getShaderPipeline()->getPipelineLayout(), vk::ShaderStageFlagBits::eFragment | vk::ShaderStageFlagBits::eVertex, 0, sizeof(MVP), &mvp });
        }
    );

    ImageReference depthRef(depthImage, depthImageView);
    ImageReference swapChainRef(swapChainImage, swapChainImageView);

    AbstractRenderPassImage baseForwardRenderPassImage = renderGraph.colorAttachment(*baseForwardPassImage);
    AbstractRenderPassImage depthRenderPassImage = renderGraph.depthAttachment(depthRef);
    AbstractRenderPassImage rtOutputRenderPassImage = renderGraph.storageImage(
                    rtShader->getShaderDescriptorSets().getStorageImage(StorageImages::raytracingOutput, frameIndex));
    AbstractRenderPassImage swapChainRenderPassImage = renderGraph.colorAttachment(swapChainRef);
    AbstractRenderPassImage blendOutputRenderPassImage = renderGraph.colorAttachment(*blendOutputImage);
    AbstractRenderPassImage visibilityRenderPassImage = renderGraph.colorAttachment(*visibilityBuffer);

    vk::Buffer histogramStorageBuffer = storageBufferManager->getStorageBuffer(StorageBuffers::histogram, frameIndex);
    RenderPassBuffer histogram = renderGraph.storageBuffer(histogramStorageBuffer, NUM_HISTOGRAM_BINS * sizeof(uint32_t));

    vk::Buffer exposureValueBuffer = storageBufferManager->getStorageBuffer(StorageBuffers::exposureValue, frameIndex);
    RenderPassBuffer exposureValue = renderGraph.storageBuffer(exposureValueBuffer, sizeof(uint32_t));
    // AbstractRenderPassImage normalRenderPassImage = renderGraph.colorAttachment(*normalBuffer);

    // RenderPass forwardPass = {
    //     .renderStage = RenderStage::forward,
    //     .reads = {},
    //     .writes = {baseForwardRenderPassImage, depthRenderPassImage, visibilityRenderPassImage},
    //     .bindPipeline = [&]() { forwardPassShader->bind(commandBuffer, frameIndex );},
    //     .toPresent = false
    // };
    // renderGraph.addPass(forwardPass);

    RenderPass rtPass = {
        .renderStage = RenderStage::raytracing,
        .imageReads = {},
        .imageWrites = {rtOutputRenderPassImage},
        .bindPipeline = [&](){ rtShader->bind(commandBuffer, frameIndex); },
        .toPresent = false
    };
    renderGraph.addPass(rtPass);

    RenderPass combinePass = {
        .renderStage = RenderStage::postProcessing,
        .imageReads = { rtOutputRenderPassImage, baseForwardRenderPassImage, *historyRenderPassImage},
        .imageWrites = { blendOutputRenderPassImage},
        .bindPipeline = [&]() { combineShader->bind(commandBuffer, frameIndex); },
        .toPresent = false
    };
    renderGraph.addPass(combinePass);

    RenderPass fillHistogram = {
        .renderStage = RenderStage::fill,
        .bufferWrites = {histogram},
        .bindPipeline = [&](){},
        .toPresent = false,
        .fillValue = 0
    };
    renderGraph.addPass(fillHistogram);

    RenderPass luminancePass = {
        .renderStage = RenderStage::compute,
        .imageReads = { blendOutputRenderPassImage },
        .imageWrites = {},
        .bufferReads = {histogram},
        .bufferWrites = {histogram},
        .bindPipeline = [&]() {luminancePassShader->bind(commandBuffer, frameIndex);},
        .toPresent = false
    };

    renderGraph.addPass(luminancePass);

    RenderPass fillAutoExposure = {
        .renderStage = RenderStage::fill,
        .bufferWrites = {exposureValue},
        .bindPipeline = [&](){},
        .toPresent = false,
        .fillValue = 0
    };
    renderGraph.addPass(fillAutoExposure);

    RenderPass autoexposurePass = {
        .renderStage = RenderStage::compute,
        .imageReads = {},
        .imageWrites = {},
        .bufferReads = {histogram},
        .bufferWrites = {exposureValue},
        .bindPipeline = [&]() {autoexposureShader->bind(commandBuffer, frameIndex);},
        .toPresent = false,
        .width = 16,
        .height = 16
    };

    renderGraph.addPass(autoexposurePass);

    RenderPass toneMappingPass = {
        .renderStage = RenderStage::postProcessing,
        .imageReads = { blendOutputRenderPassImage},
        .imageWrites = { swapChainRenderPassImage},
        .bufferReads = {exposureValue},
        .bindPipeline = [&]() { toneMappingShader->bind(commandBuffer, frameIndex); },
        .toPresent = true
    };
    renderGraph.addPass(toneMappingPass);

    RenderPass copyToHistory = {
        .renderStage = RenderStage::copy,
        .imageReads = { blendOutputRenderPassImage},
        .imageWrites = { *historyRenderPassImage},
        .bindPipeline = [&](){},
        .toPresent = false,
        .width  = static_cast<uint32_t>(width),
        .height = static_cast<uint32_t>(height),
    };
    renderGraph.addPass(copyToHistory);

    // RenderPass copyToSwapchain = {
    //     .renderStage = RenderStage::copy,
    //     .reads = { blendOutputRenderPassImage},
    //     .writes = { swapChainRenderPassImage},
    //     .bindPipeline = [&](){},
    //     .toPresent = true,
    //     .width  = static_cast<uint32_t>(width),
    //     .height = static_cast<uint32_t>(height),
    //
    // };
    // renderGraph.addPass(copyToSwapchain);


    renderGraph.execute(commandBuffer, *barrierManager, *sceneManager, screenQuad, &*depthImageView, *swapChainExtent);
    light.frameCount++;
    commandBuffer.end();



}


void Renderer::renderModel(vk::raii::CommandBuffer& commandBuffer, Model& model, int instanceIndex,  vk::Viewport viewport, vk::Rect2D rect2D) {
    //bind viewport + scissor
    VkDeviceSize offsets[] = {0};
    commandBuffer.setViewport(0, viewport);
    commandBuffer.setScissor(0, rect2D);
    commandBuffer.bindVertexBuffers(0, **model.vertexBuffer, offsets);
    if (model.normalBuffer.has_value()) {
        commandBuffer.bindVertexBuffers(1, **model.normalBuffer, offsets);
    }
    if (model.textureCoordBuffer.has_value()) {
        commandBuffer.bindVertexBuffers(2, **model.textureCoordBuffer, offsets);
    }
    if (model.numIndices > 0) {
        commandBuffer.bindIndexBuffer(**model.indexBuffer, 0, vk::IndexType::eUint32);
        commandBuffer.drawIndexed(model.numIndices, 1, 0, 0, instanceIndex);
    } else {
        commandBuffer.draw(model.numVertices, 1, 0, 0);

    }

}

void Renderer::traceRays(vk::raii::CommandBuffer &commandBuffer, vk::Viewport viewport, vk::Rect2D rect2D, int width, int height, int depth) {
    commandBuffer.setViewport(0, viewport);
    commandBuffer.setScissor(0, rect2D);
    if (width == 0 || height == 0) return;
    RaytracingShaderPipeline* rtShaderPipeline = dynamic_cast<RaytracingShaderPipeline*> (shaderRegistry->getShader(Shaders::raytracing)->getShaderPipeline().get());
    commandBuffer.traceRaysKHR(*rtShaderPipeline->getRegion(RaytracingRegion::rayGen),
                                *rtShaderPipeline->getRegion(RaytracingRegion::miss),
                                *rtShaderPipeline->getRegion(RaytracingRegion::closestHit),
                                *rtShaderPipeline->getRegion(RaytracingRegion::callable), width, height, depth);
}

void Renderer::resizeImageViews(ShaderDescriptorSets& rtDescriptorSets,
                    vk::raii::ImageView& depthImageView, int width, int height, int frameIndex) {
    resourceManager->resizeResources(numFramesSinceResize, frameIndex, *device, width, height);
    if (numFramesSinceResize == 0) {
        Image* historyImage = &(this->imageViewManager->getImage(RenderPassImages::historyBuffer, 0));
        historyRenderPassImage.emplace(renderGraph.colorAttachment(*historyImage));
    }
    if (numFramesSinceResize < Config::maxFramesInFlight) {
        depthTextureViews[frameIndex] = TextureView{.imageView = depthImageView};
        rtDescriptorSets.setTextureSampler(RTShaderSlots::depthBuffer, depthTextureViews[frameIndex], vk::ImageLayout::eDepthAttachmentStencilReadOnlyOptimal,frameIndex);
        // TextureView* normalTextureView = this->imageViewManager->getTextureView(RenderPassImages::normalBuffer, frameIndex);
    }

    numFramesSinceResize++;
}

void Renderer::cleanUp() {
    this->shaderRegistry->cleanUp();
    this->accelStructureManager->cleanUp();
    this->imageViewManager->cleanUp();
    this->textureBufferManager->cleanUp();
    this->storageBufferManager->cleanUp();
}



glm::mat4 Renderer::createProjectionMatrix() {
    float fov = glm::radians(70.0f);
    int width, height;
    glfwGetFramebufferSize(Application::get()->getWindow(), &width, &height);
    if (width == 0 || height == 0) return glm::mat4();
    float aspect = (float)width / (float)height;
    float nearPlane = 0.1f;
    float farPlane = 1000.0f;


    glm::mat4 proj = glm::perspectiveRH_ZO(fov, aspect, nearPlane, farPlane);
    proj[1][1] *= -1;
    return proj;
}

void Renderer::reloadShaders() {
    device->waitIdle();
    this->shaderRegistry->reloadAll();
    light.frameCount = 0;
}

//Note: remember to do the bounds check when actually writing the shader
//because we are doing ceil to ignore extra invocations
void Renderer::dispatchCompute(vk::raii::CommandBuffer &commandBuffer, int width, int height) {
    commandBuffer.dispatch(calculateGroupCount(width), calculateGroupCount(height), 1);
}

int Renderer::calculateGroupCount(float resolution) {
    return std::ceil(resolution / NUM_WORKGROUP_THREADS);
}


void Renderer::initScreenQuad(vk::raii::PhysicalDevice& physicalDevice) {
    std::vector<float> screenQuadVertices = {
        -1.0f, -1.0f,  0.0f,
        -1.0f,  1.0f,  0.0f,
         1.0f, -1.0f,  0.0f,
         1.0f,  1.0f,  0.0f
    };

    std::vector<float> screenQuadUv = {
        0.0f, 0.0f,
        0.0f, 1.0f,
        1.0f, 0.0f,
        1.0f, 1.0f
    };

    std::vector<uint32_t> screenQuadIndices = {
        0, 1, 2,
        1, 3, 2
    };
    screenQuad = loader.load(screenQuadVertices, screenQuadIndices, std::nullopt, screenQuadUv, *device, physicalDevice);
}


