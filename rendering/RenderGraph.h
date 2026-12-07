

#ifndef VULKAN_TEST_RENDERGRAPH_H
#define VULKAN_TEST_RENDERGRAPH_H
#include <functional>
#include <variant>
#include <vector>
#include <vulkan/vulkan.hpp>
#include <vulkan/vulkan_raii.hpp>

#include "../syncronization/BarrierManager.h"
#include "../shader-pipeline/ShaderDescriptorSets.h"

#include "../Loader.h"
#include "../shader-pipeline/ShaderPipeline.h"

class Entity;
class SceneManager;

enum class ImageType {
    storageImage,
    attachment
};

enum class BufferType {
    ubo,
    storageBuffer
};

enum class AttachmentFormatType {
    color,
    depth
};

enum class RenderStage {
    forward,
    postProcessing,
    raytracing,
    compute,
    copy,
    fill
};




template<ImageHandleProvider T>
struct RenderPassImage {
    uint32_t prevState = 0;

    AttachmentFormatType attachmentFormatType;
    ImageType imageType;
    T& imageResource;

    RenderPassImage(AttachmentFormatType attachmentFormatType,
                ImageType type,
                T& img)
    : attachmentFormatType(attachmentFormatType),
      imageType(type),
      imageResource(img){}
};

struct RenderPassBuffer {
    uint32_t prevState = 0;
    BufferType bufferType;
    vk::Buffer buffer;
    uint32_t bufferSize;

    RenderPassBuffer(BufferType bufferType, vk::Buffer buffer, uint32_t bufferSize) :
                        bufferType(bufferType),
                        buffer(buffer),
                        bufferSize(bufferSize) {

    }
};



using AbstractRenderPassImage =
    std::variant<RenderPassImage<Image>, RenderPassImage<ImageReference>>;

struct RenderPass {
    RenderStage renderStage;
    std::vector<std::reference_wrapper<AbstractRenderPassImage>> imageReads;
    std::vector<std::reference_wrapper<AbstractRenderPassImage>> imageWrites;
    std::vector<std::reference_wrapper<RenderPassBuffer>> bufferReads;
    std::vector<std::reference_wrapper<RenderPassBuffer>> bufferWrites;
    std::function<void()> bindPipeline;
    bool toPresent = false;
    uint32_t width = 0;
    uint32_t height = 0;
    uint32_t fillValue = 0;
};

class RenderGraph {
    bool initialized = false;
    std::vector<RenderPass> renderPasses;
    std::function<void(Model&)> renderModel;
    std::function<void()> traceRays;
    std::function<void(int, int)> dispatchCompute;
    std::function<void()> updateTransformUniform;

    public:

        template<ImageHandleProvider T>
        AbstractRenderPassImage colorAttachment(T& image) {
            return RenderPassImage(AttachmentFormatType::color, ImageType::attachment, image);
        }


        template<ImageHandleProvider T>
        AbstractRenderPassImage depthAttachment(T& image) {
            return RenderPassImage(AttachmentFormatType::depth, ImageType::attachment, image);
        }

        template<ImageHandleProvider T>
        AbstractRenderPassImage storageImage(T& image) {
            return RenderPassImage(AttachmentFormatType::color, ImageType::storageImage, image);
        }

        RenderPassBuffer storageBuffer(vk::Buffer buffer, int bufferSize) {
            return RenderPassBuffer(BufferType::storageBuffer, buffer, bufferSize);
        }

        RenderPassBuffer uniformBuffer(vk::Buffer buffer, int bufferSize) {
            return RenderPassBuffer(BufferType::ubo, buffer, bufferSize);
        }

        void initCallbacks(std::function<void(Model&)> model, std::function<void()> rays, std::function<void(int, int)> compute, std::function<
                           void()> transform);

        void addPass(RenderPass& renderPass);
        void execute(vk::raii::CommandBuffer& commandBuffer, BarrierManager &barrierManager, SceneManager &sceneManager, Model &screenQuad, vk::ImageView const* swapChainDepthView,
                                    vk::Extent2D swapChainExtent);

    private:
    void executeRenderPass(RenderPass& renderPass, vk::raii::CommandBuffer &commandBuffer, BarrierManager& barrierManager,
        SceneManager &sceneManager, Model &screenQuad, vk::ImageView const *swapChainDepthView, vk::Extent2D swapChainExtent);


    void initResourceStates(std::variant<RenderPassImage<Image>, RenderPassImage<ImageReference>, RenderPassBuffer> renderPassResource, uint32_t *
                            prevState);


    void resolveBarriers(RenderPass& renderPass, BarrierManager& barrierManager, vk::raii::CommandBuffer& commandBuffer);
    static uint32_t getResourceStage(RenderStage renderStage);
};



#endif //VULKAN_TEST_RENDERGRAPH_H
