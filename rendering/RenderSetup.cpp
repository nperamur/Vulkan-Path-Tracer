

#include "RenderSetup.h"

#include "Renderer.h"
#include "ResourceManager.h"
#include "../Application.h"
#include "../shader-pipeline/ComputeShaderPipeline.h"


void RenderSetup::registerImageViews(ResourceManager& resourceManager) {
    TextureBufferBindingInfo baseColorBindingInfo = TextureBufferBindingInfo(
        TextureBuffers::baseColor,
        {ShaderBinding(Shaders::raytracing, RTShaderSlots::baseColorTextures)}
    );
    TextureBufferBindingInfo normalMapBindingInfo = TextureBufferBindingInfo(
        TextureBuffers::normalMap,
        {ShaderBinding(Shaders::raytracing, RTShaderSlots::normalMapTextures)}
    );
    TextureBufferBindingInfo metallicRoughnessBindingInfo = TextureBufferBindingInfo(
        TextureBuffers::metallicRoughnessMap,
        {ShaderBinding(Shaders::raytracing, RTShaderSlots::metallicRoughnessTextures)}
    );
    resourceManager.addTextureBuffers({
        baseColorBindingInfo, normalMapBindingInfo, metallicRoughnessBindingInfo
    });

    int width, height;
    glfwGetFramebufferSize(Application::get()->getWindow(), &width, &height);

    resourceManager.addImage(
        RenderPassImages::baseForwardPass,
        {ShaderBinding(Shaders::combineShader, CombineShaderSlots::firstImage, Resources::textureSampler)},
        ImageOutputType::attachment, VK_FORMAT_B8G8R8A8_SRGB, width, height);

    resourceManager.addImage(
        RenderPassImages::historyBuffer,
        {ShaderBinding(Shaders::combineShader, CombineShaderSlots::historyBuffer, Resources::textureSampler)},
        ImageOutputType::attachment, VK_FORMAT_R32G32B32A32_SFLOAT, width, height, 1);


    resourceManager.addImage(
        RenderPassImages::blendOutput,
{ShaderBinding(Shaders::toneMapping, ToneMappingShaderSlots::baseImage, Resources::textureSampler),
            ShaderBinding(Shaders::luminancePass, LuminancePassShaderSlots::inputImage, Resources::textureSampler)},
         ImageOutputType::attachment, VK_FORMAT_R32G32B32A32_SFLOAT, width, height);


    resourceManager.addImage(
        RenderPassImages::normalBuffer,
{ShaderBinding(Shaders::raytracing, RTShaderSlots::normalBuffer, Resources::textureSampler)},
        ImageOutputType::attachment, VK_FORMAT_R32G32B32A32_SFLOAT, width, height);

    resourceManager.addImage(
        RenderPassImages::visibilityBuffer,
{ShaderBinding(Shaders::raytracing, RTShaderSlots::visibilityBuffer, Resources::textureSampler)},
        ImageOutputType::attachment, VK_FORMAT_R32G32B32A32_SFLOAT, width, height);


    resourceManager.addExternalImage(
        {ShaderBinding(Shaders::raytracing, RTShaderSlots::depthBuffer, Resources::textureSampler)}, ImageOutputType::attachment);

    resourceManager.addImage(
        StorageImages::raytracingOutput,
        {ShaderBinding(Shaders::raytracing, RTShaderSlots::rtOutput, Resources::storageImage),
         ShaderBinding(Shaders::combineShader, CombineShaderSlots::secondImage, Resources::textureSampler)},
         ImageOutputType::storageImage, VK_FORMAT_R32G32B32A32_SFLOAT, width, height);



}



void RenderSetup::setUpDescriptorSets(vk::raii::Device& device, vk::raii::PhysicalDevice& physicalDevice, ResourceManager& resourceManager,
                            SceneManager& sceneManager, VmaAllocator* allocator, ShaderRegistry& shaderRegistry,
                            std::vector<Material>& materials, vk::Format& swapChainImageFormat) {
        auto& triangleCDFBuffer = sceneManager.getTriangleCDFBuffer();
    auto& lightCDFBuffer = sceneManager.getLightCDFBuffer();
    auto& lightDataBuffer = sceneManager.getLightData();
    auto& emissiveVerticesBuffer = sceneManager.getEmissiveVertices();

    //Note to self: 12 bytes (padding) + 4 bytes = 16 bytes.
    size_t lightBufferSize = 12 + sizeof(int) + lightDataBuffer.size() * sizeof(LightData);
    void* lightBufferPointer = malloc(lightBufferSize);
    if (!lightBufferPointer) throw std::bad_alloc();

    int numLights = static_cast<int>(lightDataBuffer.size());
    memcpy(lightBufferPointer, &numLights, sizeof(int));
    void* lightDataBufferAddress = static_cast<char *>(lightBufferPointer) + sizeof(int) + 12;
    memcpy(lightDataBufferAddress, lightDataBuffer.data(), lightDataBuffer.size() * sizeof(LightData));
    std::array<uint32_t, NUM_HISTOGRAM_BINS> bins{};
    std::vector<float> exposureValue = {0.0f};

    resourceManager.addAccelerationStructure(
        {ShaderBinding(Shaders::raytracing, RTShaderSlots::accelerationStructure, Resources::accelerationStructure)});

    resourceManager.addBuffer(StorageBuffers::materialsBuffer, {ShaderBinding(Shaders::raytracing, RTShaderSlots::materialsBuffer, Resources::storageBuffer)}, materials.data(), materials.size() * sizeof(Material), false);

    static const std::vector<float> dummyBuffer = {0.0f};
    std::vector<float> triangleCDFToUse = !triangleCDFBuffer.empty() ? triangleCDFBuffer : dummyBuffer;
    std::vector<float> lightCDFToUse = !lightCDFBuffer.empty() ? lightCDFBuffer : dummyBuffer;
    std::vector<float> emissiveVerticesToUse = !emissiveVerticesBuffer.empty() ? emissiveVerticesBuffer : dummyBuffer;


    resourceManager.addBuffer(StorageBuffers::triangleCdfBuffer, {ShaderBinding(Shaders::raytracing, RTShaderSlots::triangleCdfBuffer, Resources::storageBuffer)}, triangleCDFToUse.data(), triangleCDFToUse.size() * sizeof(float), false);

    resourceManager.addBuffer(StorageBuffers::lightCdfBuffer, {ShaderBinding(Shaders::raytracing, RTShaderSlots::lightCdfBuffer, Resources::storageBuffer)}, lightCDFToUse.data(), lightCDFToUse.size() * sizeof(float), false);

    resourceManager.addBuffer(StorageBuffers::emissiveVerticesBuffer, {ShaderBinding(Shaders::raytracing, RTShaderSlots::emissiveVerticesBuffer, Resources::storageBuffer)}, emissiveVerticesToUse.data(), emissiveVerticesToUse.size() * sizeof(float), false);

    resourceManager.addBuffer(StorageBuffers::lightDataBuffer, {ShaderBinding(Shaders::raytracing, RTShaderSlots::lightDataBuffer, Resources::storageBuffer)}, lightBufferPointer, lightBufferSize, false);

    resourceManager.addBuffer(StorageBuffers::histogram, {ShaderBinding(Shaders::luminancePass, LuminancePassShaderSlots::histogram, Resources::storageBuffer),
                                  ShaderBinding(Shaders::autoexposurePass, AutoExposurePassShaderSlots::histogram, Resources::storageBuffer)}, bins.data(), NUM_HISTOGRAM_BINS * sizeof(uint32_t), false);

    resourceManager.addBuffer(StorageBuffers::exposureValue,
{ShaderBinding(Shaders::autoexposurePass, AutoExposurePassShaderSlots::exposureValue, Resources::storageBuffer),
                ShaderBinding(Shaders::toneMapping, ToneMappingShaderSlots::exposureValue, Resources::storageBuffer)}, exposureValue.data(), sizeof(uint32_t), false);

    resourceManager.addBuffer(UniformBuffers::lightUBO, {ShaderBinding(Shaders::raytracing, RTShaderSlots::lightUBO, Resources::uniformBuffer)}, true);
    resourceManager.addBuffer(UniformBuffers::inverseViewProj, {ShaderBinding(Shaders::raytracing, RTShaderSlots::inverseViewProj, Resources::uniformBuffer)}, true);

    registerShaders(allocator, physicalDevice, resourceManager, shaderRegistry, device, swapChainImageFormat, materials);
    resourceManager.initDescriptorSets();

    free(lightBufferPointer);




}


void RenderSetup::registerShaders(VmaAllocator* allocator, vk::raii::PhysicalDevice& physicalDevice, ResourceManager& resourceManager, ShaderRegistry&
                                  shaderRegistry, vk::raii::Device& device, vk::Format& swapChainImageFormat, std::vector<Material>& materials) {
    DescriptorsInfo forwardPassDescriptorsInfo = {
        .staticData = {.numUBOs = 0, .numTextureSamplers = 0},
        .dynamicData = {.numUBOs = 2, .numTextureSamplers = 0}
    };
    DescriptorsInfo raytracingDescriptorsInfo = resourceManager.getDescriptorsInfo(Shaders::raytracing);
    DescriptorsInfo combineShadersDescriptorsInfo = resourceManager.getDescriptorsInfo(Shaders::combineShader);
    DescriptorsInfo toneMappingDescriptorsInfo = resourceManager.getDescriptorsInfo(Shaders::toneMapping);
    DescriptorsInfo luminancePassDescriptorsInfo = resourceManager.getDescriptorsInfo(Shaders::luminancePass);
    DescriptorsInfo autoexposurePassDescriptorsInfo = resourceManager.getDescriptorsInfo(Shaders::autoexposurePass);

    shaderRegistry.registerShader(std::make_unique<Shader>(std::make_unique<ShaderPair>(Shaders::forwardPass, device,
                                            std::vector<vk::Format>{swapChainImageFormat, vk::Format::eR32G32B32A32Sfloat}, *allocator, 2),
                                            forwardPassDescriptorsInfo));

    shaderRegistry.registerShader(std::make_unique<Shader>(std::move(std::make_unique<RaytracingShaderPipeline>(Shaders::raytracing, device,
                                                        physicalDevice, *allocator, materials.size())), raytracingDescriptorsInfo));

    shaderRegistry.registerShader(std::make_unique<Shader>(std::make_unique<ShaderPair>(Shaders::combineShader, device,
                                    std::vector<vk::Format>{vk::Format::eR32G32B32A32Sfloat}, *allocator, 1),  combineShadersDescriptorsInfo));


    shaderRegistry.registerShader(std::make_unique<Shader>(std::make_unique<ShaderPair>(Shaders::toneMapping, device,
                                    std::vector<vk::Format>{vk::Format::eB8G8R8A8Srgb}, *allocator, 1), toneMappingDescriptorsInfo));

    shaderRegistry.registerShader(std::make_unique<Shader>(std::make_unique<ComputeShaderPipeline>(Shaders::luminancePass, device, *allocator), luminancePassDescriptorsInfo));

    shaderRegistry.registerShader(std::make_unique<Shader>(std::make_unique<ComputeShaderPipeline>(Shaders::autoexposurePass, device, *allocator), autoexposurePassDescriptorsInfo));

}
