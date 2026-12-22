// A thin layer over Vulkan 1.3 for this one renderer: device, frames, memory, pipelines. Nothing general.
#pragma once
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>
#include <volk.h>
#include <vk_mem_alloc.h>

struct SDL_Window;

struct Buffer {
    VkBuffer handle = VK_NULL_HANDLE;
    VmaAllocation memory = nullptr;
    uint8_t* map = nullptr;
    VkDeviceAddress address = 0;
    VkDeviceSize size = 0;
};
struct Image {
    VkImage handle = VK_NULL_HANDLE;
    VmaAllocation memory = nullptr;
    VkImageView view = VK_NULL_HANDLE;
    VkFormat format = VK_FORMAT_UNDEFINED;
    uint32_t width = 0, height = 0, layers = 1, mips = 1;
};
struct Slice {                          // memory for this frame only
    uint8_t* map;
    VkDeviceAddress address;
    VkBuffer buffer;
    VkDeviceSize offset;
};
struct PipelineInfo {
    std::span<const uint32_t> vert, frag;
    VkPipelineLayout layout;
    VkFormat colour;
    VkFormat depth = VK_FORMAT_UNDEFINED;
    VkSampleCountFlagBits samples = VK_SAMPLE_COUNT_1_BIT;
    bool write = true, blend = false;
    VkCompareOp compare = VK_COMPARE_OP_GREATER_OR_EQUAL;
    VkCullModeFlags cull = VK_CULL_MODE_NONE;
    float bias = 0;                     // depth bias; with no colour format the pipeline writes depth only
};

class Gpu {
public:
    // Draws to a window, or with none to an image that can be read back.
    void init(SDL_Window* window, uint32_t width, uint32_t height, bool validate);
    ~Gpu();

    // Frame. begin() returns false when there is nothing to draw to (minimised or resizing).
    bool begin();
    void end();
    Slice alloc(VkDeviceSize size, VkDeviceSize align = 16);
    void stamp(const char* name);                       // GPU time since the previous stamp goes to `name`
    struct Timing { const char* name; double ms; };
    std::vector<Timing> timings;                        // of the newest finished frame
    double gpuMs = 0;

    Buffer buffer(VkDeviceSize size, VkBufferUsageFlags usage, bool mapped);
    Image image(uint32_t w, uint32_t h, uint32_t layers, VkFormat f, VkImageUsageFlags usage,
                VkSampleCountFlagBits samples = VK_SAMPLE_COUNT_1_BIT, bool array = false, uint32_t mips = 1);
    void destroy(Buffer& b);
    void destroy(Image& i);
    VkPipelineLayout layout(uint32_t pushBytes, VkDescriptorSetLayout set = VK_NULL_HANDLE, VkDescriptorSetLayout second = VK_NULL_HANDLE);
    VkPipeline pipeline(const PipelineInfo& p);
    VkDescriptorSetLayout setLayout(uint32_t textures);
    VkDescriptorSet set(VkDescriptorSetLayout l);
    enum Sampling { Nearest, Linear, Repeat, Compare, Slanted };      // Slanted: repeats, with mip levels, sharp at low angles
    void write(VkDescriptorSet s, uint32_t binding, const Image& i, Sampling how);
    // Everything uses the general layout, so one memory barrier covers all of it.
    void barrier(VkPipelineStageFlags2 from, VkAccessFlags2 fromAccess, VkPipelineStageFlags2 to, VkAccessFlags2 toAccess);
    void toGeneral(const Image& i, bool keep = false);
    void now(auto&& record) { VkCommandBuffer c = beginNow(); record(c); endNow(c); }
    std::vector<uint8_t> readBack();                    // the last frame, RGBA, when there is no window
    void waitIdle() { vkDeviceWaitIdle(device); }

    VkDevice device = VK_NULL_HANDLE;
    VkCommandBuffer cmd = VK_NULL_HANDLE;
    Image target;                                       // what this frame ends up in
    uint64_t frame = 0;
    static constexpr int kFrames = 2;
    std::string name;
    bool small = false;                                 // no graphics card of its own: spare it

private:
    void swapchain();
    VkCommandBuffer beginNow();
    void endNow(VkCommandBuffer c);
    struct Frame {
        VkCommandPool pool;
        VkCommandBuffer cmd;
        VkSemaphore acquired;
        Buffer ring;
        VkDeviceSize used = 0;
        VkQueryPool queries;
        std::vector<const char*> stamps;
        uint64_t value = 0;
    } frames_[kFrames];
    SDL_Window* window_ = nullptr;
    VkInstance instance_ = VK_NULL_HANDLE;
    VkDebugUtilsMessengerEXT messenger_ = VK_NULL_HANDLE;
    VkPhysicalDevice physical_ = VK_NULL_HANDLE;
    VkSurfaceKHR surface_ = VK_NULL_HANDLE;
    VkQueue queue_ = VK_NULL_HANDLE;
    uint32_t family_ = 0;
    VmaAllocator vma_ = nullptr;
    VkSwapchainKHR swapchain_ = VK_NULL_HANDLE;
    std::vector<Image> images_;
    std::vector<VkSemaphore> rendered_;
    uint32_t index_ = 0;
    bool stale_ = false;
    VkSemaphore timeline_ = VK_NULL_HANDLE;
    VkDescriptorPool sets_ = VK_NULL_HANDLE;
    VkSampler linear_ = VK_NULL_HANDLE, nearest_ = VK_NULL_HANDLE, repeat_ = VK_NULL_HANDLE, compare_ = VK_NULL_HANDLE, slanted_ = VK_NULL_HANDLE;
    float tick_ = 1;
};

void vkCheck(VkResult r, const char* what);
