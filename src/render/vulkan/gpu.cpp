// The graphics card through Vulkan 1.3. Everything uses the general layout, so barriers are few and plain: one before copies,
// one after them, one after each pass. Data reaches shaders as whole storage buffers (push descriptors, set 1).
#include "render/gpu.hpp"
#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <map>
#include <utility>
#include <volk.h>
#include <vk_mem_alloc.h>

namespace {
constexpr int kFrames = 2, kStamps = 16;
constexpr uint32_t kBuffers = 8;                        // storage buffers a pipeline may have
constexpr uint64_t kRing = 24 << 20;
constexpr VkShaderStageFlags kStages = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;

struct VBuffer { VkBuffer buffer = VK_NULL_HANDLE; VmaAllocation memory = nullptr; uint8_t* map = nullptr; };
struct VImage { VkImage image = VK_NULL_HANDLE; VmaAllocation memory = nullptr; VkImageView view = VK_NULL_HANDLE; };
struct VTextures { VkDescriptorSet set; uint32_t count; };
struct VPipeline { VkPipeline pipeline; VkPipelineLayout layout; int buffers; };
VkBuffer of(const Buffer& b) { return static_cast<VBuffer*>(b.handle)->buffer; }
VImage& of(const Image& i) { return *static_cast<VImage*>(i.handle); }

[[noreturn]] void giveUp(const char* why) {
    fprintf(stderr, "%s\n", why);
#ifdef _WIN32                                           // started by a click there is nobody who reads the line above
    if (SDL_WasInit(SDL_INIT_VIDEO)) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "WW2", why, nullptr);
#endif
    std::exit(1);
}
void check(VkResult r, const char* what) {
    if (r >= 0) return;
    char s[200];
    snprintf(s, sizeof s, "Vulkan: %s failed (%d)", what, int(r)), giveUp(s);
}
VKAPI_ATTR VkBool32 VKAPI_CALL complain(VkDebugUtilsMessageSeverityFlagBitsEXT, VkDebugUtilsMessageTypeFlagsEXT, const VkDebugUtilsMessengerCallbackDataEXT* d, void*) {
    static int n = 0;
    if (n++ < 20) fprintf(stderr, "validation: %s\n", d->pMessage);
    return VK_FALSE;
}
VkFormat of(Format f) {
    switch (f) {
    case Format::None: return VK_FORMAT_UNDEFINED;
    case Format::R8: return VK_FORMAT_R8_UNORM;
    case Format::R8U: return VK_FORMAT_R8_UINT;
    case Format::RG8U: return VK_FORMAT_R8G8_UINT;
    case Format::R16: return VK_FORMAT_R16_UNORM;
    case Format::RGBA8: return VK_FORMAT_R8G8B8A8_UNORM;
    case Format::RGBA8S: return VK_FORMAT_R8G8B8A8_SRGB;
    case Format::BGRA8S: return VK_FORMAT_B8G8R8A8_SRGB;
    case Format::Hdr: return VK_FORMAT_B10G11R11_UFLOAT_PACK32;
    case Format::Depth: return VK_FORMAT_D32_SFLOAT;
    case Format::Bc7: return VK_FORMAT_BC7_UNORM_BLOCK;
    case Format::Bc7S: return VK_FORMAT_BC7_SRGB_BLOCK;
    }
    return VK_FORMAT_UNDEFINED;
}
VkImageAspectFlags aspect(const Image& i) { return i.format == Format::Depth ? VK_IMAGE_ASPECT_DEPTH_BIT : VK_IMAGE_ASPECT_COLOR_BIT; }
}  // namespace

struct Gpu::Impl {
    struct Frame {
        VkCommandPool pool;
        VkCommandBuffer cmd;
        VkSemaphore acquired;
        Buffer ring;
        uint64_t used = 0;
        VkDescriptorSet common;                         // set 0: the frame block and the samplers
        VkQueryPool queries;
        std::vector<const char*> stamps;
        uint64_t value = 0;
    } frames[kFrames];
    SDL_Window* window = nullptr;
    VkInstance instance = VK_NULL_HANDLE;
    VkDebugUtilsMessengerEXT messenger = VK_NULL_HANDLE;
    VkPhysicalDevice physical = VK_NULL_HANDLE;
    VkDevice device = VK_NULL_HANDLE;
    VkSurfaceKHR surface = VK_NULL_HANDLE;
    VkQueue queue = VK_NULL_HANDLE;
    uint32_t family = 0;
    VmaAllocator vma = nullptr;
    VkSwapchainKHR swapchain = VK_NULL_HANDLE;
    std::vector<Image> images;
    std::vector<VkSemaphore> rendered;
    uint32_t index = 0;
    bool stale = false;
    VkSemaphore timeline = VK_NULL_HANDLE;
    VkDescriptorPool sets = VK_NULL_HANDLE;
    VkSampler samplers[5] = {};
    float tick = 1;

    VkCommandBuffer cmd = VK_NULL_HANDLE;               // of the frame, or loose
    bool inFrame = false, copying = false;
    Pass pass;
    VkPipelineLayout now = VK_NULL_HANDLE;              // of the pipeline in use
    // Copies made outside a frame wait here and go to the card together, before the next frame or when they grow big.
    VkCommandPool loosePool = VK_NULL_HANDLE;
    std::vector<VBuffer> loose;
    uint64_t looseBytes = 0, looseUsed = 0, looseSize = 0;

    VkDescriptorSetLayout commonSet = VK_NULL_HANDLE, bufferSet = VK_NULL_HANDLE;
    std::map<uint32_t, VkDescriptorSetLayout> textureSets;              // by number of images
    std::map<std::pair<uint32_t, uint32_t>, VkPipelineLayout> layouts;  // by those of sets 2 and 3
    std::vector<std::pair<uint64_t, std::function<void()>>> gone;       // to destroy once this frame is over

    VBuffer make(uint64_t size, VkBufferUsageFlags usage, VmaAllocationCreateFlags flags) {
        VBuffer b;
        VkBufferCreateInfo c{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
        c.size = size, c.usage = usage;
        VmaAllocationCreateInfo a{};
        a.usage = VMA_MEMORY_USAGE_AUTO, a.flags = flags ? flags | VMA_ALLOCATION_CREATE_MAPPED_BIT : 0;
        VmaAllocationInfo info;
        check(vmaCreateBuffer(vma, &c, &a, &b.buffer, &b.memory, &info), "buffer");
        b.map = static_cast<uint8_t*>(info.pMappedData);
        return b;
    }
    VBuffer staging(uint64_t size) { return make(size, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT); }
    void barrier(VkPipelineStageFlags2 a, VkAccessFlags2 aa, VkPipelineStageFlags2 b, VkAccessFlags2 ba) {
        VkMemoryBarrier2 m{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2, nullptr, a, aa, b, ba};
        VkDependencyInfo d{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
        d.memoryBarrierCount = 1, d.pMemoryBarriers = &m;
        vkCmdPipelineBarrier2(cmd, &d);
    }
    void toGeneral(VkCommandBuffer c, const Image& i, bool keep = false) {
        VkImageMemoryBarrier2 b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
        b.srcStageMask = b.dstStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
        b.srcAccessMask = VK_ACCESS_2_MEMORY_WRITE_BIT, b.dstAccessMask = VK_ACCESS_2_MEMORY_WRITE_BIT | VK_ACCESS_2_MEMORY_READ_BIT;
        b.oldLayout = keep ? VK_IMAGE_LAYOUT_GENERAL : VK_IMAGE_LAYOUT_UNDEFINED, b.newLayout = VK_IMAGE_LAYOUT_GENERAL;
        b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        b.image = of(i).image, b.subresourceRange = {aspect(i), 0, i.mips, 0, i.layers};
        VkDependencyInfo d{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
        d.imageMemoryBarrierCount = 1, d.pImageMemoryBarriers = &b;
        vkCmdPipelineBarrier2(c, &d);
    }
    // Where copies are recorded: in the frame, or into commands of their own.
    VkCommandBuffer copies() {
        if (inFrame) {
            if (!copying) barrier(VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT, VK_ACCESS_2_MEMORY_READ_BIT, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT), copying = true;
            return cmd;
        }
        if (cmd) return cmd;
        VkCommandPoolCreateInfo p{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
        p.queueFamilyIndex = family;
        check(vkCreateCommandPool(device, &p, nullptr, &loosePool), "command pool");
        VkCommandBufferAllocateInfo a{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        a.commandPool = loosePool, a.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY, a.commandBufferCount = 1;
        check(vkAllocateCommandBuffers(device, &a, &cmd), "command buffer");
        VkCommandBufferBeginInfo b{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        vkBeginCommandBuffer(cmd, &b);
        return cmd;
    }
    void flush() {                                      // the loose commands
        if (inFrame || !cmd) return;
        vkEndCommandBuffer(cmd);
        for (auto& b : loose) vmaFlushAllocation(vma, b.memory, 0, VK_WHOLE_SIZE);
        VkSubmitInfo s{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        s.commandBufferCount = 1, s.pCommandBuffers = &cmd;
        check(vkQueueSubmit(queue, 1, &s, VK_NULL_HANDLE), "submit");
        vkQueueWaitIdle(queue);
        vkDestroyCommandPool(device, loosePool, nullptr);
        for (auto& b : loose) vmaDestroyBuffer(vma, b.buffer, b.memory);
        loose.clear(), cmd = VK_NULL_HANDLE, looseBytes = looseUsed = looseSize = 0;
    }
    // Copy the caller's data to where the card can fetch it.
    void stage(Gpu& g, const void* data, uint64_t bytes, VkBuffer& from, uint64_t& at) {
        if (inFrame) {
            Frame& f = frames[g.frame % kFrames];
            if (bytes <= 4 << 20 && f.used + bytes + 64 <= kRing / 2) {       // the rest is for what the frame draws
                const Raw r = g.take(bytes, 16);
                std::memcpy(r.map, data, bytes), from = of(r.buffer), at = r.at;
                return;
            }
            VBuffer b = staging(bytes);
            std::memcpy(b.map, data, bytes), vmaFlushAllocation(vma, b.memory, 0, bytes);
            gone.push_back({g.frame + 1, [this, b] { vmaDestroyBuffer(vma, b.buffer, b.memory); }});
            from = b.buffer, at = 0;
            return;
        }
        if (looseBytes > 256 << 20) flush();
        if (loose.empty() || looseUsed + bytes > looseSize) looseSize = std::max<uint64_t>(bytes, 32 << 20), looseUsed = 0, looseBytes += looseSize, loose.push_back(staging(looseSize));
        std::memcpy(loose.back().map + looseUsed, data, bytes);
        from = loose.back().buffer, at = looseUsed, looseUsed = (looseUsed + bytes + 15) / 16 * 16;
    }
    void bury(uint64_t done) {
        size_t n = 0;
        while (n < gone.size() && gone[n].first <= done) gone[n].second(), ++n;
        gone.erase(gone.begin(), gone.begin() + long(n));
    }
    VkDescriptorSetLayout textureSet(uint32_t n) {
        auto& l = textureSets[n];
        if (l) return l;
        std::vector<VkDescriptorSetLayoutBinding> b(n);
        for (uint32_t i = 0; i < n; ++i) b[i] = {i, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 1, kStages, nullptr};
        VkDescriptorSetLayoutCreateInfo c{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
        c.bindingCount = n, c.pBindings = b.data();
        check(vkCreateDescriptorSetLayout(device, &c, nullptr, &l), "set layout");
        return l;
    }
    VkPipelineLayout layout(uint32_t a, uint32_t b) {
        auto& l = layouts[{a, b}];
        if (l) return l;
        VkDescriptorSetLayout s[4] = {commonSet, bufferSet, a || b ? textureSet(a) : VK_NULL_HANDLE, b ? textureSet(b) : VK_NULL_HANDLE};
        VkPushConstantRange r{kStages, 0, kConstants};
        VkPipelineLayoutCreateInfo c{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
        c.setLayoutCount = b ? 4 : a ? 3 : 2, c.pSetLayouts = s, c.pushConstantRangeCount = 1, c.pPushConstantRanges = &r;
        check(vkCreatePipelineLayout(device, &c, nullptr, &l), "pipeline layout");
        return l;
    }
    void makeSwapchain(Gpu& g);
};

Gpu::Gpu() : i_(std::make_unique<Impl>()) {}
uint64_t Gpu::windowFlags() { return SDL_WINDOW_VULKAN; }

void Gpu::init(SDL_Window* window, uint32_t width, uint32_t height, bool validate) {
    Impl& i = *i_;
    i.window = window;
    check(volkInitialize(), "loading Vulkan");
    std::vector<const char*> ext, layers;
    if (window) {
        Uint32 n = 0;
        auto e = SDL_Vulkan_GetInstanceExtensions(&n);
        ext.assign(e, e + n);
    }
    VkDebugUtilsMessengerCreateInfoEXT dbg{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
    dbg.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
    dbg.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
    dbg.pfnUserCallback = complain;
    if (validate) layers.push_back("VK_LAYER_KHRONOS_validation"), ext.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    app.pApplicationName = "ww2", app.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    ici.pApplicationInfo = &app;
    ici.enabledExtensionCount = uint32_t(ext.size()), ici.ppEnabledExtensionNames = ext.data();
    ici.enabledLayerCount = uint32_t(layers.size()), ici.ppEnabledLayerNames = layers.data();
    if (validate) ici.pNext = &dbg;
    check(vkCreateInstance(&ici, nullptr, &i.instance), "vkCreateInstance");
    volkLoadInstance(i.instance);
    if (validate) vkCreateDebugUtilsMessengerEXT(i.instance, &dbg, nullptr, &i.messenger);
    if (window && !SDL_Vulkan_CreateSurface(window, i.instance, nullptr, &i.surface)) {
        giveUp((std::string("no surface: ") + SDL_GetError()).c_str());
    }

    // Device: discrete before integrated before software, with a queue that can draw and present.
    uint32_t n = 0;
    vkEnumeratePhysicalDevices(i.instance, &n, nullptr);
    std::vector<VkPhysicalDevice> devs(n);
    vkEnumeratePhysicalDevices(i.instance, &n, devs.data());
    int best = -1;
    VkPhysicalDeviceProperties props{};
    for (auto d : devs) {
        VkPhysicalDeviceProperties p;
        vkGetPhysicalDeviceProperties(d, &p);
        if (p.apiVersion < VK_API_VERSION_1_3) continue;
        int score = p.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU ? 3 : p.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU ? 2 : 1;
        uint32_t q = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(d, &q, nullptr);
        std::vector<VkQueueFamilyProperties> fams(q);
        vkGetPhysicalDeviceQueueFamilyProperties(d, &q, fams.data());
        for (uint32_t k = 0; k < q; ++k) {
            VkBool32 present = VK_TRUE;
            if (i.surface) vkGetPhysicalDeviceSurfaceSupportKHR(d, k, i.surface, &present);
            if ((fams[k].queueFlags & VK_QUEUE_GRAPHICS_BIT) && present && score > best) best = score, i.physical = d, i.family = k, props = p;
        }
    }
    if (!i.physical) giveUp("no graphics card with Vulkan 1.3, or an old driver");
    name = props.deviceName, small = props.deviceType != VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU, mostLayers = props.limits.maxImageArrayLayers, mostBytes = props.limits.maxStorageBufferRange;
    i.tick = props.limits.timestampPeriod;

    float prio = 1;
    VkDeviceQueueCreateInfo qci{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
    qci.queueFamilyIndex = i.family, qci.queueCount = 1, qci.pQueuePriorities = &prio;
    VkPhysicalDeviceVulkan13Features f13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
    f13.dynamicRendering = f13.synchronization2 = f13.shaderDemoteToHelperInvocation = VK_TRUE;      // the last: `discard` in the leaves
    VkPhysicalDeviceVulkan12Features f12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES, &f13};
    f12.timelineSemaphore = f12.hostQueryReset = VK_TRUE;
    VkPhysicalDeviceFeatures2 f{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &f12};
    VkPhysicalDeviceFeatures can;
    vkGetPhysicalDeviceFeatures(i.physical, &can);
    bc7 = can.textureCompressionBC;                     // some small cards lack it
    f.features.samplerAnisotropy = VK_TRUE, f.features.textureCompressionBC = can.textureCompressionBC;
    VkDeviceCreateInfo dci{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, &f};
    const char* need[] = {VK_KHR_PUSH_DESCRIPTOR_EXTENSION_NAME, VK_KHR_SWAPCHAIN_EXTENSION_NAME};
    dci.queueCreateInfoCount = 1, dci.pQueueCreateInfos = &qci;
    dci.enabledExtensionCount = window ? 2 : 1, dci.ppEnabledExtensionNames = need;
    check(vkCreateDevice(i.physical, &dci, nullptr, &i.device), "vkCreateDevice");
    volkLoadDevice(i.device);
    vkGetDeviceQueue(i.device, i.family, 0, &i.queue);

    VmaVulkanFunctions fn{};
    fn.vkGetInstanceProcAddr = vkGetInstanceProcAddr, fn.vkGetDeviceProcAddr = vkGetDeviceProcAddr;
    VmaAllocatorCreateInfo aci{};
    aci.physicalDevice = i.physical, aci.device = i.device, aci.instance = i.instance;
    aci.vulkanApiVersion = VK_API_VERSION_1_3, aci.pVulkanFunctions = &fn;
    check(vmaCreateAllocator(&aci, &i.vma), "allocator");

    // Samplers, in the order of shaders/common.glsl: nearest, smooth, repeating, comparing, and sharp at low angles.
    VkSamplerCreateInfo sm{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
    sm.addressModeU = sm.addressModeV = sm.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sm.maxLod = VK_LOD_CLAMP_NONE;
    check(vkCreateSampler(i.device, &sm, nullptr, &i.samplers[0]), "sampler");
    sm.magFilter = sm.minFilter = VK_FILTER_LINEAR;
    check(vkCreateSampler(i.device, &sm, nullptr, &i.samplers[1]), "sampler");
    sm.addressModeU = sm.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT, sm.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
    check(vkCreateSampler(i.device, &sm, nullptr, &i.samplers[2]), "sampler");
    sm.anisotropyEnable = VK_TRUE, sm.maxAnisotropy = small ? 2.0f : 8.0f;
    check(vkCreateSampler(i.device, &sm, nullptr, &i.samplers[4]), "sampler");
    sm.anisotropyEnable = VK_FALSE;
    sm.addressModeU = sm.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE, sm.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
    sm.compareEnable = VK_TRUE, sm.compareOp = VK_COMPARE_OP_LESS_OR_EQUAL;
    check(vkCreateSampler(i.device, &sm, nullptr, &i.samplers[3]), "sampler");

    VkDescriptorSetLayoutBinding cb[6] = {{0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, 1, kStages, nullptr}}, bb[kBuffers];
    for (uint32_t k = 0; k < 5; ++k) cb[k + 1] = {k + 1, VK_DESCRIPTOR_TYPE_SAMPLER, 1, kStages, &i.samplers[k]};
    for (uint32_t k = 0; k < kBuffers; ++k) bb[k] = {k, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, kStages, nullptr};
    VkDescriptorSetLayoutCreateInfo lc{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    lc.bindingCount = 6, lc.pBindings = cb;
    check(vkCreateDescriptorSetLayout(i.device, &lc, nullptr, &i.commonSet), "set layout");
    lc.bindingCount = kBuffers, lc.pBindings = bb, lc.flags = VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR;
    check(vkCreateDescriptorSetLayout(i.device, &lc, nullptr, &i.bufferSet), "set layout");
    VkDescriptorPoolSize ps[3] = {{VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 256}, {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, kFrames}, {VK_DESCRIPTOR_TYPE_SAMPLER, 5 * kFrames}};
    VkDescriptorPoolCreateInfo dpi{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
    dpi.maxSets = 64, dpi.poolSizeCount = 3, dpi.pPoolSizes = ps;
    dpi.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
    check(vkCreateDescriptorPool(i.device, &dpi, nullptr, &i.sets), "descriptor pool");

    VkSemaphoreTypeCreateInfo tl{VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO};
    tl.semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE;
    VkSemaphoreCreateInfo sci{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO, &tl};
    check(vkCreateSemaphore(i.device, &sci, nullptr, &i.timeline), "timeline");
    sci.pNext = nullptr;
    for (auto& fr : i.frames) {
        VkCommandPoolCreateInfo pci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
        pci.queueFamilyIndex = i.family;
        check(vkCreateCommandPool(i.device, &pci, nullptr, &fr.pool), "command pool");
        VkCommandBufferAllocateInfo cai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        cai.commandPool = fr.pool, cai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY, cai.commandBufferCount = 1;
        check(vkAllocateCommandBuffers(i.device, &cai, &fr.cmd), "command buffer");
        check(vkCreateSemaphore(i.device, &sci, nullptr, &fr.acquired), "semaphore");
        fr.ring = {new VBuffer(i.make(kRing, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT)), kRing};
        VkQueryPoolCreateInfo qp{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
        qp.queryType = VK_QUERY_TYPE_TIMESTAMP, qp.queryCount = kStamps;
        check(vkCreateQueryPool(i.device, &qp, nullptr, &fr.queries), "queries");
        vkResetQueryPool(i.device, fr.queries, 0, kStamps);
        VkDescriptorSetAllocateInfo a{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
        a.descriptorPool = i.sets, a.descriptorSetCount = 1, a.pSetLayouts = &i.commonSet;
        check(vkAllocateDescriptorSets(i.device, &a, &fr.common), "descriptor set");
        VkDescriptorBufferInfo bi{of(fr.ring), 0, 1024};
        VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
        w.dstSet = fr.common, w.descriptorCount = 1, w.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, w.pBufferInfo = &bi;
        vkUpdateDescriptorSets(i.device, 1, &w, 0, nullptr);
    }
    if (window) i.makeSwapchain(*this);
    else target = image({.width = width, .height = height, .format = Format::RGBA8S, .target = true});
}

Gpu::~Gpu() {
    Impl& i = *i_;
    if (!i.device) return;
    if (!i.window) destroy(target);
    waitIdle();
    for (auto& f : i.frames) {
        auto* r = static_cast<VBuffer*>(f.ring.handle);
        vmaDestroyBuffer(i.vma, r->buffer, r->memory), delete r;
        vkDestroyCommandPool(i.device, f.pool, nullptr), vkDestroySemaphore(i.device, f.acquired, nullptr), vkDestroyQueryPool(i.device, f.queries, nullptr);
    }
    for (auto& m : i.images) vkDestroyImageView(i.device, of(m).view, nullptr), delete &of(m);
    for (auto s : i.rendered) vkDestroySemaphore(i.device, s, nullptr);
    if (i.swapchain) vkDestroySwapchainKHR(i.device, i.swapchain, nullptr);
    for (auto& [_, l] : i.layouts) vkDestroyPipelineLayout(i.device, l, nullptr);
    for (auto& [_, l] : i.textureSets) vkDestroyDescriptorSetLayout(i.device, l, nullptr);
    vkDestroyDescriptorSetLayout(i.device, i.commonSet, nullptr), vkDestroyDescriptorSetLayout(i.device, i.bufferSet, nullptr);
    vkDestroyDescriptorPool(i.device, i.sets, nullptr);
    for (auto s : i.samplers) vkDestroySampler(i.device, s, nullptr);
    vkDestroySemaphore(i.device, i.timeline, nullptr);
    vmaDestroyAllocator(i.vma);
    vkDestroyDevice(i.device, nullptr);
    if (i.surface) SDL_Vulkan_DestroySurface(i.instance, i.surface, nullptr);
    if (i.messenger) vkDestroyDebugUtilsMessengerEXT(i.instance, i.messenger, nullptr);
    vkDestroyInstance(i.instance, nullptr);
}

void Gpu::Impl::makeSwapchain(Gpu& g) {
    vkDeviceWaitIdle(device);
    VkSurfaceCapabilitiesKHR caps;
    check(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physical, surface, &caps), "surface");
    int w = 0, h = 0;
    SDL_GetWindowSizeInPixels(window, &w, &h);
    VkExtent2D e = caps.currentExtent.width != UINT32_MAX ? caps.currentExtent
                 : VkExtent2D{std::clamp(uint32_t(w), caps.minImageExtent.width, caps.maxImageExtent.width),
                              std::clamp(uint32_t(h), caps.minImageExtent.height, caps.maxImageExtent.height)};
    g.target.width = g.target.height = 0;
    if (!e.width || !e.height) return;
    uint32_t n = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(physical, surface, &n, nullptr);
    std::vector<VkSurfaceFormatKHR> fs(n);
    vkGetPhysicalDeviceSurfaceFormatsKHR(physical, surface, &n, fs.data());
    Format format = Format::None;
    for (auto& f : fs) {
        if (f.colorSpace != VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) continue;
        format = f.format == VK_FORMAT_B8G8R8A8_SRGB ? Format::BGRA8S : f.format == VK_FORMAT_R8G8B8A8_SRGB ? Format::RGBA8S : Format::None;
        if (format != Format::None) break;
    }
    if (format == Format::None) { fprintf(stderr, "Vulkan: the window takes no sRGB picture\n"); std::exit(1); }
    VkSwapchainCreateInfoKHR sc{VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};
    sc.surface = surface;
    sc.minImageCount = std::max(caps.minImageCount, 3u);
    if (caps.maxImageCount) sc.minImageCount = std::min(sc.minImageCount, caps.maxImageCount);
    sc.imageFormat = of(format), sc.imageColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR, sc.imageExtent = e, sc.imageArrayLayers = 1;
    sc.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    sc.preTransform = caps.currentTransform, sc.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    sc.presentMode = VK_PRESENT_MODE_FIFO_KHR, sc.clipped = VK_TRUE, sc.oldSwapchain = swapchain;
    VkSwapchainKHR fresh;
    check(vkCreateSwapchainKHR(device, &sc, nullptr, &fresh), "swapchain");
    for (auto& i : images) vkDestroyImageView(device, of(i).view, nullptr), delete &of(i);
    for (auto s : rendered) vkDestroySemaphore(device, s, nullptr);
    if (swapchain) vkDestroySwapchainKHR(device, swapchain, nullptr);
    swapchain = fresh;
    vkGetSwapchainImagesKHR(device, swapchain, &n, nullptr);
    std::vector<VkImage> im(n);
    vkGetSwapchainImagesKHR(device, swapchain, &n, im.data());
    images.assign(n, {}), rendered.assign(n, VK_NULL_HANDLE);
    for (uint32_t k = 0; k < n; ++k) {
        auto* v = new VImage{im[k]};
        images[k].handle = v, images[k].format = format, images[k].width = e.width, images[k].height = e.height;
        VkImageViewCreateInfo c{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        c.image = im[k], c.viewType = VK_IMAGE_VIEW_TYPE_2D, c.format = of(format);
        c.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        check(vkCreateImageView(device, &c, nullptr, &v->view), "view");
        VkSemaphoreCreateInfo s{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
        check(vkCreateSemaphore(device, &s, nullptr, &rendered[k]), "semaphore");
    }
    g.target = images[0];
    stale = false;
}

bool Gpu::begin() {
    Impl& i = *i_;
    Impl::Frame& f = i.frames[frame % kFrames];
    i.flush();
    if (f.value) {
        VkSemaphoreWaitInfo w{VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO};
        w.semaphoreCount = 1, w.pSemaphores = &i.timeline, w.pValues = &f.value;
        check(vkWaitSemaphores(i.device, &w, UINT64_MAX), "waiting for the GPU");
        uint64_t t[kStamps];
        auto n = uint32_t(f.stamps.size());
        if (n > 1 && vkGetQueryPoolResults(i.device, f.queries, 0, n, sizeof t, t, 8, VK_QUERY_RESULT_64_BIT) == VK_SUCCESS) {
            timings.clear();
            for (uint32_t k = 1; k < n; ++k) timings.push_back({f.stamps[k], double(t[k] - t[k - 1]) * i.tick / 1e6});
            gpuMs = double(t[n - 1] - t[0]) * i.tick / 1e6;
        }
        vkResetQueryPool(i.device, f.queries, 0, kStamps);
        i.bury(f.value);
        f.value = 0;
    }
    if (i.window) {
        int w = 0, h = 0;
        SDL_GetWindowSizeInPixels(i.window, &w, &h);
        if (i.stale || uint32_t(w) != target.width || uint32_t(h) != target.height) i.makeSwapchain(*this);
        if (!target.width) return false;
        VkResult r = vkAcquireNextImageKHR(i.device, i.swapchain, UINT64_MAX, f.acquired, VK_NULL_HANDLE, &i.index);
        if (r == VK_ERROR_OUT_OF_DATE_KHR) { i.stale = true; return false; }
        i.stale = r == VK_SUBOPTIMAL_KHR;
        check(r, "acquire");
        target = i.images[i.index];
    }
    f.used = 0, f.stamps.clear();
    vkResetCommandPool(i.device, f.pool, 0);
    i.cmd = f.cmd, i.inFrame = true, i.copying = false;
    VkCommandBufferBeginInfo b{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    b.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(i.cmd, &b);
    stamp("");
    i.toGeneral(i.cmd, target);
    return true;
}

void Gpu::end() {
    Impl& i = *i_;
    Impl::Frame& f = i.frames[frame % kFrames];
    if (i.window) {
        VkImageMemoryBarrier2 b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
        b.srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, b.srcAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
        b.dstStageMask = VK_PIPELINE_STAGE_2_NONE;
        b.oldLayout = VK_IMAGE_LAYOUT_GENERAL, b.newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
        b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        b.image = of(target).image, b.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        VkDependencyInfo d{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
        d.imageMemoryBarrierCount = 1, d.pImageMemoryBarriers = &b;
        vkCmdPipelineBarrier2(i.cmd, &d);
    }
    if (i.copying) i.barrier(VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT, VK_ACCESS_2_MEMORY_READ_BIT), i.copying = false;
    check(vkEndCommandBuffer(i.cmd), "recording");
    vmaFlushAllocation(i.vma, static_cast<VBuffer*>(f.ring.handle)->memory, 0, f.used);
    f.value = frame + 1;                                 // frame n signals n + 1
    VkSemaphoreSubmitInfo wait{VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO}, signal[2] = {{VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO}, {VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO}};
    wait.semaphore = f.acquired, wait.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
    signal[0].semaphore = i.timeline, signal[0].value = f.value, signal[0].stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
    if (i.window) signal[1].semaphore = i.rendered[i.index], signal[1].stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
    VkCommandBufferSubmitInfo c{VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO};
    c.commandBuffer = i.cmd;
    VkSubmitInfo2 s{VK_STRUCTURE_TYPE_SUBMIT_INFO_2};
    s.waitSemaphoreInfoCount = i.window ? 1 : 0, s.pWaitSemaphoreInfos = &wait;
    s.commandBufferInfoCount = 1, s.pCommandBufferInfos = &c;
    s.signalSemaphoreInfoCount = i.window ? 2 : 1, s.pSignalSemaphoreInfos = signal;
    check(vkQueueSubmit2(i.queue, 1, &s, VK_NULL_HANDLE), "submit");
    if (i.window) {
        VkPresentInfoKHR p{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
        p.waitSemaphoreCount = 1, p.pWaitSemaphores = &i.rendered[i.index];
        p.swapchainCount = 1, p.pSwapchains = &i.swapchain, p.pImageIndices = &i.index;
        VkResult r = vkQueuePresentKHR(i.queue, &p);
        if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR) i.stale = true;
        else check(r, "present");
    }
    i.cmd = VK_NULL_HANDLE, i.inFrame = false;
    ++frame;
}

Gpu::Raw Gpu::take(uint64_t size, uint64_t align) {
    Impl::Frame& f = i_->frames[frame % kFrames];
    const uint64_t at = (f.used + align - 1) / align * align;
    if (at + size > kRing) { fprintf(stderr, "frame memory is full\n"); std::exit(1); }
    f.used = at + size;
    return {static_cast<VBuffer*>(f.ring.handle)->map + at, f.ring, at};
}
void Gpu::stamp(const char* n) {
    Impl::Frame& f = i_->frames[frame % kFrames];
    if (f.stamps.size() < kStamps) vkCmdWriteTimestamp2(i_->cmd, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, f.queries, uint32_t(f.stamps.size())), f.stamps.push_back(n);
}

Buffer Gpu::buffer(uint64_t size) {
    return {new VBuffer(i_->make(size, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, 0)), size};
}
Image Gpu::image(const ImageInfo& f) {
    Image i{nullptr, f.format, f.width, f.height, f.layers, f.mips};
    auto* v = new VImage;
    i.handle = v;
    VkImageCreateInfo c{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    c.imageType = VK_IMAGE_TYPE_2D, c.format = of(f.format), c.extent = {f.width, f.height, 1}, c.mipLevels = f.mips, c.arrayLayers = f.layers;
    c.samples = VkSampleCountFlagBits(f.samples), c.tiling = VK_IMAGE_TILING_OPTIMAL;
    if (f.format == Format::Depth) c.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
    else c.usage = f.target ? VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT : VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    if (f.samples == 1) c.usage |= VK_IMAGE_USAGE_SAMPLED_BIT;
    else if (f.format != Format::Depth) c.usage |= VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT;
    if ((f.format == Format::RGBA8S || f.format == Format::BGRA8S) && f.target) c.usage |= VK_IMAGE_USAGE_TRANSFER_SRC_BIT;        // for readBack()
    VmaAllocationCreateInfo a{};
    a.usage = VMA_MEMORY_USAGE_AUTO;
    check(vmaCreateImage(i_->vma, &c, &a, &v->image, &v->memory, nullptr), "image");
    VkImageViewCreateInfo vc{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    vc.image = v->image, vc.viewType = f.array ? VK_IMAGE_VIEW_TYPE_2D_ARRAY : VK_IMAGE_VIEW_TYPE_2D, vc.format = c.format;
    vc.subresourceRange = {aspect(i), 0, f.mips, 0, f.layers};
    check(vkCreateImageView(i_->device, &vc, nullptr, &v->view), "view");
    i_->toGeneral(i_->copies(), i);
    return i;
}
Textures Gpu::textures(std::initializer_list<const Image*> images) {
    const auto n = uint32_t(images.size());
    const VkDescriptorSetLayout l = i_->textureSet(n);
    VkDescriptorSetAllocateInfo a{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
    a.descriptorPool = i_->sets, a.descriptorSetCount = 1, a.pSetLayouts = &l;
    auto* t = new VTextures{VK_NULL_HANDLE, n};
    check(vkAllocateDescriptorSets(i_->device, &a, &t->set), "descriptor set");
    std::vector<VkDescriptorImageInfo> d;
    for (auto* m : images) d.push_back({VK_NULL_HANDLE, of(*m).view, VK_IMAGE_LAYOUT_GENERAL});
    VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
    w.dstSet = t->set, w.descriptorCount = n, w.descriptorType = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, w.pImageInfo = d.data();
    vkUpdateDescriptorSets(i_->device, 1, &w, 0, nullptr);
    return {t};
}
void Gpu::destroy(Buffer& b) {
    if (auto* v = static_cast<VBuffer*>(b.handle)) i_->gone.push_back({frame + 1, [i = i_.get(), v] { vmaDestroyBuffer(i->vma, v->buffer, v->memory), delete v; }});
    b = {};
}
void Gpu::destroy(Image& m) {
    if (auto* v = static_cast<VImage*>(m.handle)) i_->gone.push_back({frame + 1, [i = i_.get(), v] { vkDestroyImageView(i->device, v->view, nullptr), vmaDestroyImage(i->vma, v->image, v->memory), delete v; }});
    m = {};
}
void Gpu::destroy(Textures& t) {
    if (auto* v = static_cast<VTextures*>(t.handle)) i_->gone.push_back({frame + 1, [i = i_.get(), v] { vkFreeDescriptorSets(i->device, i->sets, 1, &v->set), delete v; }});
    t = {};
}
void Gpu::destroy(Pipeline& p) {
    if (auto* v = static_cast<VPipeline*>(p.handle)) i_->gone.push_back({frame + 1, [i = i_.get(), v] { vkDestroyPipeline(i->device, v->pipeline, nullptr), delete v; }});
    p = {};
}
void Gpu::waitIdle() {
    if (i_->inFrame) { fprintf(stderr, "waitIdle() within a frame\n"); std::exit(1); }
    i_->flush();
    vkDeviceWaitIdle(i_->device);
    i_->bury(UINT64_MAX);
}

void Gpu::write(const Buffer& b, uint64_t at, const void* data, uint64_t bytes) {
    if (!bytes) return;
    VkBufferCopy r{0, at, bytes};
    VkBuffer from;
    i_->stage(*this, data, bytes, from, r.srcOffset);
    vkCmdCopyBuffer(i_->copies(), from, of(b), 1, &r);
}
void Gpu::write(const Image& m, const Part& p, const void* data, uint64_t bytes) {
    if (!bytes) return;
    if (bytes != uint64_t(p.width) * p.height * bytesOf(m.format)) { fprintf(stderr, "wrong size of data for an image\n"); std::exit(1); }
    VkBufferImageCopy r{};
    VkBuffer from;
    i_->stage(*this, data, bytes, from, r.bufferOffset);
    r.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, p.mip, p.layer, 1};
    r.imageOffset = {int32_t(p.x), int32_t(p.y), 0}, r.imageExtent = {p.width, p.height, 1};
    vkCmdCopyBufferToImage(i_->copies(), from, of(m).image, VK_IMAGE_LAYOUT_GENERAL, 1, &r);
}

Pipeline Gpu::pipeline(const PipelineInfo& p) {
    VkShaderModule m[2];
    VkPipelineShaderStageCreateInfo st[2];
    const uint32_t stages = p.frag.bytes ? 2 : 1;
    for (uint32_t i = 0; i < stages; ++i) {
        const Shader& s = i ? p.frag : p.vert;
        VkShaderModuleCreateInfo c{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
        c.codeSize = s.bytes, c.pCode = static_cast<const uint32_t*>(s.code);
        check(vkCreateShaderModule(i_->device, &c, nullptr, &m[i]), "shader");
        st[i] = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO};
        st[i].stage = i ? VK_SHADER_STAGE_FRAGMENT_BIT : VK_SHADER_STAGE_VERTEX_BIT, st[i].module = m[i], st[i].pName = "main";
    }
    const VkFormat colour = of(p.colour);
    VkPipelineRenderingCreateInfo r{VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO};
    r.colorAttachmentCount = p.colour != Format::None, r.pColorAttachmentFormats = &colour, r.depthAttachmentFormat = of(p.depth);
    VkPipelineVertexInputStateCreateInfo vi{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
    ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    VkPipelineViewportStateCreateInfo vp{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
    vp.viewportCount = vp.scissorCount = 1;
    VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
    rs.cullMode = VK_CULL_MODE_NONE, rs.frontFace = VK_FRONT_FACE_CLOCKWISE, rs.lineWidth = 1;
    rs.depthBiasEnable = p.bias != 0, rs.depthBiasConstantFactor = p.bias, rs.depthBiasSlopeFactor = p.bias;
    VkPipelineMultisampleStateCreateInfo ms{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
    ms.rasterizationSamples = VkSampleCountFlagBits(p.samples);
    VkPipelineDepthStencilStateCreateInfo ds{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
    ds.depthTestEnable = p.depth != Format::None, ds.depthWriteEnable = p.write;
    ds.depthCompareOp = p.compare == Compare::Always ? VK_COMPARE_OP_ALWAYS : p.compare == Compare::Less ? VK_COMPARE_OP_LESS_OR_EQUAL : p.compare == Compare::Greater ? VK_COMPARE_OP_GREATER_OR_EQUAL : VK_COMPARE_OP_EQUAL;
    VkPipelineColorBlendAttachmentState ba{};
    ba.colorWriteMask = 15, ba.blendEnable = p.blend;
    ba.srcColorBlendFactor = ba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
    ba.dstColorBlendFactor = ba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    VkPipelineColorBlendStateCreateInfo cb{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
    cb.attachmentCount = r.colorAttachmentCount, cb.pAttachments = &ba;
    VkDynamicState dy[2] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    VkPipelineDynamicStateCreateInfo dn{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
    dn.dynamicStateCount = 2, dn.pDynamicStates = dy;
    VkGraphicsPipelineCreateInfo c{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, &r};
    c.stageCount = stages, c.pStages = st, c.pVertexInputState = &vi, c.pInputAssemblyState = &ia, c.pViewportState = &vp;
    c.pRasterizationState = &rs, c.pMultisampleState = &ms, c.pDepthStencilState = &ds, c.pColorBlendState = &cb, c.pDynamicState = &dn;
    uint32_t n[2] = {};
    for (int k = 0; k < 2; ++k) if (p.textures[k]) n[k] = static_cast<VTextures*>(p.textures[k].handle)->count;
    c.layout = i_->layout(n[0], n[1]);
    auto* out = new VPipeline{VK_NULL_HANDLE, c.layout, p.buffers};
    check(vkCreateGraphicsPipelines(i_->device, VK_NULL_HANDLE, 1, &c, nullptr, &out->pipeline), "pipeline");
    for (uint32_t i = 0; i < stages; ++i) vkDestroyShaderModule(i_->device, m[i], nullptr);
    return {out};
}

void Gpu::frameBlock(const void* data, size_t bytes) {
    const Raw r = take(1024, 256);
    std::memcpy(r.map, data, bytes);
    const auto at = uint32_t(r.at);
    vkCmdBindDescriptorSets(i_->cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, i_->layout(0, 0), 0, 1, &i_->frames[frame % kFrames].common, 1, &at);
}
void Gpu::pass(const Pass& p) {
    Impl& i = *i_;
    if (i.copying) i.barrier(VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT, VK_ACCESS_2_MEMORY_READ_BIT), i.copying = false;
    for (auto* m : {p.colour, p.resolve, p.depth}) if (m && m->handle != target.handle) i.toGeneral(i.cmd, *m);
    VkRenderingAttachmentInfo col{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO}, dep{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    const Image& size = p.colour ? *p.colour : *p.depth;
    VkRenderingInfo ri{VK_STRUCTURE_TYPE_RENDERING_INFO};
    ri.renderArea = {{0, 0}, {size.width, size.height}}, ri.layerCount = 1;
    if (p.colour) {
        col.imageView = of(*p.colour).view, col.imageLayout = VK_IMAGE_LAYOUT_GENERAL;
        col.loadOp = p.clear ? VK_ATTACHMENT_LOAD_OP_CLEAR : VK_ATTACHMENT_LOAD_OP_DONT_CARE, col.storeOp = p.resolve ? VK_ATTACHMENT_STORE_OP_DONT_CARE : VK_ATTACHMENT_STORE_OP_STORE;
        if (p.resolve) col.resolveMode = VK_RESOLVE_MODE_AVERAGE_BIT, col.resolveImageView = of(*p.resolve).view, col.resolveImageLayout = VK_IMAGE_LAYOUT_GENERAL;
        ri.colorAttachmentCount = 1, ri.pColorAttachments = &col;
    }
    if (p.depth) {
        dep.imageView = of(*p.depth).view, dep.imageLayout = VK_IMAGE_LAYOUT_GENERAL;
        dep.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR, dep.storeOp = p.keepDepth ? VK_ATTACHMENT_STORE_OP_STORE : VK_ATTACHMENT_STORE_OP_DONT_CARE, dep.clearValue.depthStencil.depth = p.far;
        ri.pDepthAttachment = &dep;
    }
    const VkViewport vp{0, 0, float(size.width), float(size.height), 0, 1};
    vkCmdSetViewport(i.cmd, 0, 1, &vp), vkCmdSetScissor(i.cmd, 0, 1, &ri.renderArea);
    vkCmdBeginRendering(i.cmd, &ri);
    i.pass = p;
}
void Gpu::endPass() {
    Impl& i = *i_;
    vkCmdEndRendering(i.cmd);
    if (i.pass.depth && i.pass.keepDepth) i.barrier(VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_READ_BIT);
    if (i.pass.colour && i.pass.colour->handle != target.handle) i.barrier(VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_READ_BIT);
}
void Gpu::use(const Pipeline& p, std::initializer_list<const Buffer*> buffers, std::initializer_list<Textures> textures) {
    Impl& i = *i_;
    auto& v = *static_cast<VPipeline*>(p.handle);
    if (int(buffers.size()) != v.buffers) { fprintf(stderr, "a pipeline was made for %d buffers and is used with %d\n", v.buffers, int(buffers.size())); std::exit(1); }
    vkCmdBindPipeline(i.cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, v.pipeline);
    i.now = v.layout;
    if (buffers.size()) {
        VkDescriptorBufferInfo b[kBuffers];
        uint32_t n = 0;
        for (auto* x : buffers) b[n++] = {of(*x), 0, VK_WHOLE_SIZE};
        VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
        w.descriptorCount = n, w.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, w.pBufferInfo = b;
        vkCmdPushDescriptorSetKHR(i.cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, v.layout, 1, 1, &w);
    }
    if (textures.size()) {
        uint32_t n = 2;
        for (auto& t : textures) {
            if (t) vkCmdBindDescriptorSets(i.cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, v.layout, n, 1, &static_cast<VTextures*>(t.handle)->set, 0, nullptr);
            ++n;
        }
    }
}
void Gpu::constants(const void* data, size_t bytes) { vkCmdPushConstants(i_->cmd, i_->now, kStages, 0, uint32_t(bytes), data); }
void Gpu::draw(uint32_t v, uint32_t n, uint32_t fv, uint32_t fi) { vkCmdDraw(i_->cmd, v, n, fv, fi); }
void Gpu::indices(const Buffer& b, bool shorts) { vkCmdBindIndexBuffer(i_->cmd, of(b), 0, shorts ? VK_INDEX_TYPE_UINT16 : VK_INDEX_TYPE_UINT32); }
void Gpu::drawIndexed(uint32_t c, uint32_t n, uint32_t first, int32_t v, uint32_t fi) { vkCmdDrawIndexed(i_->cmd, c, n, first, v, fi); }

std::vector<uint8_t> Gpu::readBack(const Image* one) {
    Impl& i = *i_;
    const Image& target = one ? *one : this->target;
    const uint64_t size = uint64_t(target.width) * target.height * 4;
    VBuffer b = i.make(size, VK_BUFFER_USAGE_TRANSFER_DST_BIT, VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT);
    const VkCommandBuffer c = i.copies();
    i.toGeneral(c, target, true);
    VkBufferImageCopy r{};
    r.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}, r.imageExtent = {target.width, target.height, 1};
    vkCmdCopyImageToBuffer(c, of(target).image, VK_IMAGE_LAYOUT_GENERAL, b.buffer, 1, &r);
    i.flush();
    vmaInvalidateAllocation(i.vma, b.memory, 0, size);
    std::vector<uint8_t> out(b.map, b.map + size);
    if (target.format == Format::BGRA8S) for (size_t k = 0; k + 3 < out.size(); k += 4) std::swap(out[k], out[k + 2]);
    vmaDestroyBuffer(i.vma, b.buffer, b.memory);
    return out;
}
