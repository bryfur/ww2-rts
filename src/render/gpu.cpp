#include "gpu.hpp"
#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>

void vkCheck(VkResult r, const char* what) {
    if (r >= 0) return;
    fprintf(stderr, "Vulkan: %s failed (%d)\n", what, int(r));
    std::exit(1);
}
static VKAPI_ATTR VkBool32 VKAPI_CALL complain(VkDebugUtilsMessageSeverityFlagBitsEXT, VkDebugUtilsMessageTypeFlagsEXT,
                                               const VkDebugUtilsMessengerCallbackDataEXT* d, void*) {
    static int n = 0;
    if (n++ < 20) fprintf(stderr, "validation: %s\n", d->pMessage);
    return VK_FALSE;
}

void Gpu::init(SDL_Window* window, uint32_t width, uint32_t height, bool validate) {
    window_ = window;
    vkCheck(volkInitialize(), "loading Vulkan");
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
    vkCheck(vkCreateInstance(&ici, nullptr, &instance_), "vkCreateInstance");
    volkLoadInstance(instance_);
    if (validate) vkCreateDebugUtilsMessengerEXT(instance_, &dbg, nullptr, &messenger_);
    if (window && !SDL_Vulkan_CreateSurface(window, instance_, nullptr, &surface_)) {
        fprintf(stderr, "no surface: %s\n", SDL_GetError());
        std::exit(1);
    }

    // Device: discrete before integrated before software, with a queue that can draw and present.
    uint32_t n = 0;
    vkEnumeratePhysicalDevices(instance_, &n, nullptr);
    std::vector<VkPhysicalDevice> devs(n);
    vkEnumeratePhysicalDevices(instance_, &n, devs.data());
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
        for (uint32_t i = 0; i < q; ++i) {
            VkBool32 present = VK_TRUE;
            if (surface_) vkGetPhysicalDeviceSurfaceSupportKHR(d, i, surface_, &present);
            if ((fams[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) && present && score > best) best = score, physical_ = d, family_ = i, props = p;
        }
    }
    if (!physical_) { fprintf(stderr, "no Vulkan 1.3 device\n"); std::exit(1); }
    name = props.deviceName, small = props.deviceType != VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU;
    tick_ = props.limits.timestampPeriod;

    float prio = 1;
    VkDeviceQueueCreateInfo qci{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
    qci.queueFamilyIndex = family_, qci.queueCount = 1, qci.pQueuePriorities = &prio;
    VkPhysicalDeviceVulkan13Features f13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
    f13.dynamicRendering = f13.synchronization2 = f13.shaderDemoteToHelperInvocation = VK_TRUE;      // the last: `discard` in the leaves
    VkPhysicalDeviceVulkan12Features f12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES, &f13};
    f12.bufferDeviceAddress = f12.scalarBlockLayout = f12.timelineSemaphore = f12.hostQueryReset = VK_TRUE;
    VkPhysicalDeviceFeatures2 f{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &f12};
    f.features.samplerAnisotropy = f.features.textureCompressionBC = VK_TRUE;
    VkDeviceCreateInfo dci{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, &f};
    const char* swap = VK_KHR_SWAPCHAIN_EXTENSION_NAME;
    dci.queueCreateInfoCount = 1, dci.pQueueCreateInfos = &qci;
    dci.enabledExtensionCount = window ? 1 : 0, dci.ppEnabledExtensionNames = &swap;
    vkCheck(vkCreateDevice(physical_, &dci, nullptr, &device), "vkCreateDevice");
    volkLoadDevice(device);
    vkGetDeviceQueue(device, family_, 0, &queue_);

    VmaVulkanFunctions fn{};
    fn.vkGetInstanceProcAddr = vkGetInstanceProcAddr, fn.vkGetDeviceProcAddr = vkGetDeviceProcAddr;
    VmaAllocatorCreateInfo aci{};
    aci.flags = VMA_ALLOCATOR_CREATE_BUFFER_DEVICE_ADDRESS_BIT;
    aci.physicalDevice = physical_, aci.device = device, aci.instance = instance_;
    aci.vulkanApiVersion = VK_API_VERSION_1_3, aci.pVulkanFunctions = &fn;
    vkCheck(vmaCreateAllocator(&aci, &vma_), "allocator");

    VkSemaphoreTypeCreateInfo tl{VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO};
    tl.semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE;
    VkSemaphoreCreateInfo sci{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO, &tl};
    vkCheck(vkCreateSemaphore(device, &sci, nullptr, &timeline_), "timeline");
    sci.pNext = nullptr;
    for (auto& fr : frames_) {
        VkCommandPoolCreateInfo pci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
        pci.queueFamilyIndex = family_;
        vkCheck(vkCreateCommandPool(device, &pci, nullptr, &fr.pool), "command pool");
        VkCommandBufferAllocateInfo cai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        cai.commandPool = fr.pool, cai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY, cai.commandBufferCount = 1;
        vkCheck(vkAllocateCommandBuffers(device, &cai, &fr.cmd), "command buffer");
        vkCheck(vkCreateSemaphore(device, &sci, nullptr, &fr.acquired), "semaphore");
        fr.ring = buffer(24 << 20, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true);
        VkQueryPoolCreateInfo qp{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
        qp.queryType = VK_QUERY_TYPE_TIMESTAMP, qp.queryCount = 16;
        vkCheck(vkCreateQueryPool(device, &qp, nullptr, &fr.queries), "queries");
        vkResetQueryPool(device, fr.queries, 0, 16);
    }
    VkDescriptorPoolSize ps{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 64};
    VkDescriptorPoolCreateInfo dpi{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
    dpi.maxSets = 16, dpi.poolSizeCount = 1, dpi.pPoolSizes = &ps;
    dpi.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
    vkCheck(vkCreateDescriptorPool(device, &dpi, nullptr, &sets_), "descriptor pool");
    VkSamplerCreateInfo sm{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
    sm.addressModeU = sm.addressModeV = sm.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sm.maxLod = VK_LOD_CLAMP_NONE;
    vkCheck(vkCreateSampler(device, &sm, nullptr, &nearest_), "sampler");
    sm.magFilter = sm.minFilter = VK_FILTER_LINEAR;
    vkCheck(vkCreateSampler(device, &sm, nullptr, &linear_), "sampler");
    sm.addressModeU = sm.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT, sm.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
    vkCheck(vkCreateSampler(device, &sm, nullptr, &repeat_), "sampler");
    sm.anisotropyEnable = VK_TRUE, sm.maxAnisotropy = small ? 2.0f : 8.0f;
    vkCheck(vkCreateSampler(device, &sm, nullptr, &slanted_), "sampler");
    sm.anisotropyEnable = VK_FALSE;
    sm.addressModeU = sm.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE, sm.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
    sm.compareEnable = VK_TRUE, sm.compareOp = VK_COMPARE_OP_LESS_OR_EQUAL;
    vkCheck(vkCreateSampler(device, &sm, nullptr, &compare_), "sampler");

    if (window) swapchain();
    else target = image(width, height, 1, VK_FORMAT_R8G8B8A8_SRGB, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT);
}

Gpu::~Gpu() {
    if (!device) return;
    vkDeviceWaitIdle(device);
    for (auto& f : frames_) {
        destroy(f.ring);
        vkDestroyCommandPool(device, f.pool, nullptr), vkDestroySemaphore(device, f.acquired, nullptr), vkDestroyQueryPool(device, f.queries, nullptr);
    }
    if (!window_) destroy(target);
    for (auto& i : images_) vkDestroyImageView(device, i.view, nullptr);
    for (auto s : rendered_) vkDestroySemaphore(device, s, nullptr);
    if (swapchain_) vkDestroySwapchainKHR(device, swapchain_, nullptr);
    vkDestroyDescriptorPool(device, sets_, nullptr);
    vkDestroySampler(device, linear_, nullptr), vkDestroySampler(device, nearest_, nullptr), vkDestroySampler(device, repeat_, nullptr), vkDestroySampler(device, compare_, nullptr), vkDestroySampler(device, slanted_, nullptr);
    vkDestroySemaphore(device, timeline_, nullptr);
    vmaDestroyAllocator(vma_);
    vkDestroyDevice(device, nullptr);
    if (surface_) SDL_Vulkan_DestroySurface(instance_, surface_, nullptr);
    if (messenger_) vkDestroyDebugUtilsMessengerEXT(instance_, messenger_, nullptr);
    vkDestroyInstance(instance_, nullptr);
}

void Gpu::swapchain() {
    vkDeviceWaitIdle(device);
    VkSurfaceCapabilitiesKHR caps;
    vkCheck(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physical_, surface_, &caps), "surface");
    int w = 0, h = 0;
    SDL_GetWindowSizeInPixels(window_, &w, &h);
    VkExtent2D e = caps.currentExtent.width != UINT32_MAX ? caps.currentExtent
                 : VkExtent2D{std::clamp(uint32_t(w), caps.minImageExtent.width, caps.maxImageExtent.width),
                              std::clamp(uint32_t(h), caps.minImageExtent.height, caps.maxImageExtent.height)};
    target.width = target.height = 0;
    if (!e.width || !e.height) return;
    uint32_t n = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(physical_, surface_, &n, nullptr);
    std::vector<VkSurfaceFormatKHR> fs(n);
    vkGetPhysicalDeviceSurfaceFormatsKHR(physical_, surface_, &n, fs.data());
    VkSurfaceFormatKHR pick = fs[0];
    for (auto& f : fs)
        if ((f.format == VK_FORMAT_B8G8R8A8_SRGB || f.format == VK_FORMAT_R8G8B8A8_SRGB) && f.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) { pick = f; break; }
    VkSwapchainCreateInfoKHR sc{VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};
    sc.surface = surface_;
    sc.minImageCount = std::max(caps.minImageCount, 3u);
    if (caps.maxImageCount) sc.minImageCount = std::min(sc.minImageCount, caps.maxImageCount);
    sc.imageFormat = pick.format, sc.imageColorSpace = pick.colorSpace, sc.imageExtent = e, sc.imageArrayLayers = 1;
    sc.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    sc.preTransform = caps.currentTransform, sc.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    sc.presentMode = VK_PRESENT_MODE_FIFO_KHR, sc.clipped = VK_TRUE, sc.oldSwapchain = swapchain_;
    VkSwapchainKHR fresh;
    vkCheck(vkCreateSwapchainKHR(device, &sc, nullptr, &fresh), "swapchain");
    for (auto& i : images_) vkDestroyImageView(device, i.view, nullptr);
    for (auto s : rendered_) vkDestroySemaphore(device, s, nullptr);
    if (swapchain_) vkDestroySwapchainKHR(device, swapchain_, nullptr);
    swapchain_ = fresh;
    vkGetSwapchainImagesKHR(device, swapchain_, &n, nullptr);
    std::vector<VkImage> im(n);
    vkGetSwapchainImagesKHR(device, swapchain_, &n, im.data());
    images_.assign(n, {}), rendered_.assign(n, VK_NULL_HANDLE);
    for (uint32_t i = 0; i < n; ++i) {
        images_[i].handle = im[i], images_[i].format = pick.format, images_[i].width = e.width, images_[i].height = e.height;
        VkImageViewCreateInfo v{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        v.image = im[i], v.viewType = VK_IMAGE_VIEW_TYPE_2D, v.format = pick.format;
        v.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        vkCheck(vkCreateImageView(device, &v, nullptr, &images_[i].view), "view");
        VkSemaphoreCreateInfo s{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
        vkCheck(vkCreateSemaphore(device, &s, nullptr, &rendered_[i]), "semaphore");
    }
    target = images_[0];
    stale_ = false;
}

bool Gpu::begin() {
    Frame& f = frames_[frame % kFrames];
    if (f.value) {
        VkSemaphoreWaitInfo w{VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO};
        w.semaphoreCount = 1, w.pSemaphores = &timeline_, w.pValues = &f.value;
        vkCheck(vkWaitSemaphores(device, &w, UINT64_MAX), "waiting for the GPU");
        uint64_t t[16];
        auto n = uint32_t(f.stamps.size());
        if (n > 1 && vkGetQueryPoolResults(device, f.queries, 0, n, sizeof t, t, 8, VK_QUERY_RESULT_64_BIT) == VK_SUCCESS) {
            timings.clear();
            for (uint32_t i = 1; i < n; ++i) timings.push_back({f.stamps[i], double(t[i] - t[i - 1]) * tick_ / 1e6});
            gpuMs = double(t[n - 1] - t[0]) * tick_ / 1e6;
        }
        vkResetQueryPool(device, f.queries, 0, 16);
        f.value = 0;
    }
    if (window_) {
        int w = 0, h = 0;
        SDL_GetWindowSizeInPixels(window_, &w, &h);
        if (stale_ || uint32_t(w) != target.width || uint32_t(h) != target.height) swapchain();
        if (!target.width) return false;
        VkResult r = vkAcquireNextImageKHR(device, swapchain_, UINT64_MAX, f.acquired, VK_NULL_HANDLE, &index_);
        if (r == VK_ERROR_OUT_OF_DATE_KHR) { stale_ = true; return false; }
        stale_ = r == VK_SUBOPTIMAL_KHR;
        vkCheck(r, "acquire");
        target = images_[index_];
    }
    f.used = 0, f.stamps.clear();
    vkResetCommandPool(device, f.pool, 0);
    cmd = f.cmd;
    VkCommandBufferBeginInfo b{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    b.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cmd, &b);
    stamp("");
    toGeneral(target);
    return true;
}

void Gpu::end() {
    Frame& f = frames_[frame % kFrames];
    if (window_) {
        VkImageMemoryBarrier2 b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
        b.srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, b.srcAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
        b.dstStageMask = VK_PIPELINE_STAGE_2_NONE;
        b.oldLayout = VK_IMAGE_LAYOUT_GENERAL, b.newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
        b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        b.image = target.handle, b.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        VkDependencyInfo d{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
        d.imageMemoryBarrierCount = 1, d.pImageMemoryBarriers = &b;
        vkCmdPipelineBarrier2(cmd, &d);
    }
    vkCheck(vkEndCommandBuffer(cmd), "recording");
    vmaFlushAllocation(vma_, f.ring.memory, 0, f.used);
    f.value = ++frame;                                   // frame n signals n
    --frame;
    VkSemaphoreSubmitInfo wait{VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO}, signal[2] = {{VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO}, {VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO}};
    wait.semaphore = f.acquired, wait.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
    signal[0].semaphore = timeline_, signal[0].value = f.value, signal[0].stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
    if (window_) signal[1].semaphore = rendered_[index_], signal[1].stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
    VkCommandBufferSubmitInfo c{VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO};
    c.commandBuffer = cmd;
    VkSubmitInfo2 s{VK_STRUCTURE_TYPE_SUBMIT_INFO_2};
    s.waitSemaphoreInfoCount = window_ ? 1 : 0, s.pWaitSemaphoreInfos = &wait;
    s.commandBufferInfoCount = 1, s.pCommandBufferInfos = &c;
    s.signalSemaphoreInfoCount = window_ ? 2 : 1, s.pSignalSemaphoreInfos = signal;
    vkCheck(vkQueueSubmit2(queue_, 1, &s, VK_NULL_HANDLE), "submit");
    if (window_) {
        VkPresentInfoKHR p{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
        p.waitSemaphoreCount = 1, p.pWaitSemaphores = &rendered_[index_];
        p.swapchainCount = 1, p.pSwapchains = &swapchain_, p.pImageIndices = &index_;
        VkResult r = vkQueuePresentKHR(queue_, &p);
        if (r == VK_ERROR_OUT_OF_DATE_KHR || r == VK_SUBOPTIMAL_KHR) stale_ = true;
        else vkCheck(r, "present");
    }
    ++frame;
}

Slice Gpu::alloc(VkDeviceSize size, VkDeviceSize align) {
    Frame& f = frames_[frame % kFrames];
    VkDeviceSize at = (f.used + align - 1) / align * align;
    if (at + size > f.ring.size) { fprintf(stderr, "frame memory is full\n"); std::exit(1); }
    f.used = at + size;
    return {f.ring.map + at, f.ring.address + at, f.ring.handle, at};
}
void Gpu::stamp(const char* n) {
    Frame& f = frames_[frame % kFrames];
    if (f.stamps.size() < 16) vkCmdWriteTimestamp2(cmd, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, f.queries, uint32_t(f.stamps.size())), f.stamps.push_back(n);
}

Buffer Gpu::buffer(VkDeviceSize size, VkBufferUsageFlags usage, bool mapped) {
    Buffer b;
    b.size = size;
    VkBufferCreateInfo c{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    c.size = size, c.usage = usage | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
    VmaAllocationCreateInfo a{};
    a.usage = VMA_MEMORY_USAGE_AUTO;
    if (mapped) a.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT;
    VmaAllocationInfo info;
    vkCheck(vmaCreateBuffer(vma_, &c, &a, &b.handle, &b.memory, &info), "buffer");
    b.map = static_cast<uint8_t*>(info.pMappedData);
    VkBufferDeviceAddressInfo d{VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO};
    d.buffer = b.handle;
    b.address = vkGetBufferDeviceAddress(device, &d);
    return b;
}
Image Gpu::image(uint32_t w, uint32_t h, uint32_t layers, VkFormat f, VkImageUsageFlags usage, VkSampleCountFlagBits samples, bool array, uint32_t mips) {
    Image i;
    i.format = f, i.width = w, i.height = h, i.layers = layers, i.mips = mips;
    VkImageCreateInfo c{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    c.imageType = VK_IMAGE_TYPE_2D, c.format = f, c.extent = {w, h, 1}, c.mipLevels = mips, c.arrayLayers = layers;
    c.samples = samples, c.tiling = VK_IMAGE_TILING_OPTIMAL, c.usage = usage;
    VmaAllocationCreateInfo a{};
    a.usage = VMA_MEMORY_USAGE_AUTO;
    vkCheck(vmaCreateImage(vma_, &c, &a, &i.handle, &i.memory, nullptr), "image");
    VkImageViewCreateInfo v{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    v.image = i.handle, v.viewType = array ? VK_IMAGE_VIEW_TYPE_2D_ARRAY : VK_IMAGE_VIEW_TYPE_2D, v.format = f;
    v.subresourceRange = {VkImageAspectFlags(f == VK_FORMAT_D32_SFLOAT ? VK_IMAGE_ASPECT_DEPTH_BIT : VK_IMAGE_ASPECT_COLOR_BIT), 0, mips, 0, layers};
    vkCheck(vkCreateImageView(device, &v, nullptr, &i.view), "view");
    return i;
}
void Gpu::destroy(Buffer& b) {
    if (b.handle) vmaDestroyBuffer(vma_, b.handle, b.memory);
    b = {};
}
void Gpu::destroy(Image& i) {
    if (i.view) vkDestroyImageView(device, i.view, nullptr);
    if (i.handle) vmaDestroyImage(vma_, i.handle, i.memory);
    i = {};
}

VkPipelineLayout Gpu::layout(uint32_t pushBytes, VkDescriptorSetLayout set, VkDescriptorSetLayout second) {
    const VkDescriptorSetLayout both[2] = {set, second};
    VkPushConstantRange r{VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, pushBytes};
    VkPipelineLayoutCreateInfo c{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    c.setLayoutCount = second ? 2 : set ? 1 : 0, c.pSetLayouts = both;
    c.pushConstantRangeCount = pushBytes ? 1 : 0, c.pPushConstantRanges = &r;
    VkPipelineLayout l;
    vkCheck(vkCreatePipelineLayout(device, &c, nullptr, &l), "pipeline layout");
    return l;
}
VkPipeline Gpu::pipeline(const PipelineInfo& p) {
    VkShaderModule m[2];
    VkPipelineShaderStageCreateInfo st[2];
    const uint32_t stages = p.frag.empty() ? 1 : 2;
    for (uint32_t i = 0; i < stages; ++i) {
        auto code = i ? p.frag : p.vert;
        VkShaderModuleCreateInfo c{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
        c.codeSize = code.size_bytes(), c.pCode = code.data();
        vkCheck(vkCreateShaderModule(device, &c, nullptr, &m[i]), "shader");
        st[i] = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO};
        st[i].stage = i ? VK_SHADER_STAGE_FRAGMENT_BIT : VK_SHADER_STAGE_VERTEX_BIT, st[i].module = m[i], st[i].pName = "main";
    }
    VkPipelineRenderingCreateInfo r{VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO};
    r.colorAttachmentCount = p.colour != VK_FORMAT_UNDEFINED, r.pColorAttachmentFormats = &p.colour, r.depthAttachmentFormat = p.depth;
    VkPipelineVertexInputStateCreateInfo vi{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
    ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    VkPipelineViewportStateCreateInfo vp{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
    vp.viewportCount = vp.scissorCount = 1;
    VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
    rs.cullMode = p.cull, rs.frontFace = VK_FRONT_FACE_CLOCKWISE, rs.lineWidth = 1;
    rs.depthBiasEnable = p.bias != 0, rs.depthBiasConstantFactor = p.bias, rs.depthBiasSlopeFactor = p.bias;
    VkPipelineMultisampleStateCreateInfo ms{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
    ms.rasterizationSamples = p.samples;
    VkPipelineDepthStencilStateCreateInfo ds{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
    ds.depthTestEnable = p.depth != VK_FORMAT_UNDEFINED, ds.depthWriteEnable = p.write, ds.depthCompareOp = p.compare;
    VkPipelineColorBlendAttachmentState ba{};
    ba.colorWriteMask = 15, ba.blendEnable = p.blend;                       // premultiplied alpha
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
    c.layout = p.layout;
    VkPipeline out;
    vkCheck(vkCreateGraphicsPipelines(device, VK_NULL_HANDLE, 1, &c, nullptr, &out), "pipeline");
    for (uint32_t i = 0; i < stages; ++i) vkDestroyShaderModule(device, m[i], nullptr);
    return out;
}

VkDescriptorSetLayout Gpu::setLayout(uint32_t n) {
    std::vector<VkDescriptorSetLayoutBinding> b(n);
    for (uint32_t i = 0; i < n; ++i) b[i] = {i, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, nullptr};
    VkDescriptorSetLayoutCreateInfo c{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    c.bindingCount = n, c.pBindings = b.data();
    VkDescriptorSetLayout l;
    vkCheck(vkCreateDescriptorSetLayout(device, &c, nullptr, &l), "set layout");
    return l;
}
VkDescriptorSet Gpu::set(VkDescriptorSetLayout l) {
    VkDescriptorSetAllocateInfo a{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
    a.descriptorPool = sets_, a.descriptorSetCount = 1, a.pSetLayouts = &l;
    VkDescriptorSet s;
    vkCheck(vkAllocateDescriptorSets(device, &a, &s), "descriptor set");
    return s;
}
void Gpu::write(VkDescriptorSet s, uint32_t binding, const Image& i, Sampling how) {
    VkDescriptorImageInfo d{how == Nearest ? nearest_ : how == Linear ? linear_ : how == Repeat ? repeat_ : how == Slanted ? slanted_ : compare_, i.view, VK_IMAGE_LAYOUT_GENERAL};
    VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
    w.dstSet = s, w.dstBinding = binding, w.descriptorCount = 1, w.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, w.pImageInfo = &d;
    vkUpdateDescriptorSets(device, 1, &w, 0, nullptr);
}
void Gpu::barrier(VkPipelineStageFlags2 a, VkAccessFlags2 aa, VkPipelineStageFlags2 b, VkAccessFlags2 ba) {
    VkMemoryBarrier2 m{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2, nullptr, a, aa, b, ba};
    VkDependencyInfo d{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    d.memoryBarrierCount = 1, d.pMemoryBarriers = &m;
    vkCmdPipelineBarrier2(cmd, &d);
}
void Gpu::toGeneral(const Image& i, bool keep) {
    VkImageMemoryBarrier2 b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
    b.srcStageMask = b.dstStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
    b.srcAccessMask = VK_ACCESS_2_MEMORY_WRITE_BIT, b.dstAccessMask = VK_ACCESS_2_MEMORY_WRITE_BIT | VK_ACCESS_2_MEMORY_READ_BIT;
    b.oldLayout = keep ? VK_IMAGE_LAYOUT_GENERAL : VK_IMAGE_LAYOUT_UNDEFINED, b.newLayout = VK_IMAGE_LAYOUT_GENERAL;
    b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.image = i.handle;
    b.subresourceRange = {VkImageAspectFlags(i.format == VK_FORMAT_D32_SFLOAT ? VK_IMAGE_ASPECT_DEPTH_BIT : VK_IMAGE_ASPECT_COLOR_BIT), 0, i.mips, 0, i.layers};
    VkDependencyInfo d{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    d.imageMemoryBarrierCount = 1, d.pImageMemoryBarriers = &b;
    vkCmdPipelineBarrier2(cmd, &d);
}

static VkCommandPool nowPool = VK_NULL_HANDLE;
VkCommandBuffer Gpu::beginNow() {
    VkCommandPoolCreateInfo p{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    p.queueFamilyIndex = family_;
    vkCheck(vkCreateCommandPool(device, &p, nullptr, &nowPool), "command pool");
    VkCommandBufferAllocateInfo a{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    a.commandPool = nowPool, a.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY, a.commandBufferCount = 1;
    VkCommandBuffer c;
    vkCheck(vkAllocateCommandBuffers(device, &a, &c), "command buffer");
    VkCommandBufferBeginInfo b{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    vkBeginCommandBuffer(c, &b);
    cmd = c;
    return c;
}
void Gpu::endNow(VkCommandBuffer c) {
    vkEndCommandBuffer(c);
    VkSubmitInfo s{VK_STRUCTURE_TYPE_SUBMIT_INFO};
    s.commandBufferCount = 1, s.pCommandBuffers = &c;
    vkCheck(vkQueueSubmit(queue_, 1, &s, VK_NULL_HANDLE), "submit");
    vkQueueWaitIdle(queue_);
    vkDestroyCommandPool(device, nowPool, nullptr);
    cmd = VK_NULL_HANDLE;
}
std::vector<uint8_t> Gpu::readBack() {
    VkDeviceSize size = VkDeviceSize(target.width) * target.height * 4;
    Buffer b;
    VkBufferCreateInfo c{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    c.size = size, c.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    VmaAllocationCreateInfo a{};
    a.usage = VMA_MEMORY_USAGE_AUTO, a.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT;
    VmaAllocationInfo info;
    vkCheck(vmaCreateBuffer(vma_, &c, &a, &b.handle, &b.memory, &info), "read-back buffer");
    now([&](VkCommandBuffer cb) {
        toGeneral(target, true);
        VkBufferImageCopy r{};
        r.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}, r.imageExtent = {target.width, target.height, 1};
        vkCmdCopyImageToBuffer(cb, target.handle, VK_IMAGE_LAYOUT_GENERAL, b.handle, 1, &r);
    });
    vmaInvalidateAllocation(vma_, b.memory, 0, size);
    auto* p = static_cast<uint8_t*>(info.pMappedData);
    std::vector<uint8_t> out(p, p + size);
    destroy(b);
    return out;
}
