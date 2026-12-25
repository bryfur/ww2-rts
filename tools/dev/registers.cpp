// registers VERT.spv FRAG.spv...: what the driver says of each fragment shader, compiled for the first card; nothing is drawn. Called by the script `registers` beside it.
#define VK_NO_PROTOTYPES
#include <vulkan/vulkan.h>
#include <dlfcn.h>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>
int main(int n, char** a) {
    void* l = dlopen("libvulkan.so.1", RTLD_NOW);
    auto gip = (PFN_vkGetInstanceProcAddr)dlsym(l, "vkGetInstanceProcAddr");
#define I(f) auto f = (PFN_##f)gip(in, #f)
#define D(f) auto f = (PFN_##f)gip(in, #f)
    VkInstance in = nullptr;
    I(vkCreateInstance);
    VkApplicationInfo ai{VK_STRUCTURE_TYPE_APPLICATION_INFO}; ai.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo ic{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO}; ic.pApplicationInfo = &ai;
    if (vkCreateInstance(&ic, nullptr, &in)) return puts("instance"), 1;
    I(vkEnumeratePhysicalDevices); I(vkCreateDevice);
    VkPhysicalDevice pd[4]; uint32_t c = 4; vkEnumeratePhysicalDevices(in, &c, pd);
    float one = 1; VkDeviceQueueCreateInfo q{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO}; q.queueCount = 1, q.pQueuePriorities = &one;
    VkPhysicalDevicePipelineExecutablePropertiesFeaturesKHR ex{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PIPELINE_EXECUTABLE_PROPERTIES_FEATURES_KHR}; ex.pipelineExecutableInfo = 1;
    VkPhysicalDeviceVulkan13Features f3{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES, &ex}; f3.dynamicRendering = f3.maintenance4 = f3.shaderDemoteToHelperInvocation = 1;
    VkPhysicalDeviceVulkan11Features f1{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES, &f3}; f1.shaderDrawParameters = 1;
    VkPhysicalDeviceFeatures2 f{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &f1};
    const char* e[] = {"VK_KHR_push_descriptor", "VK_KHR_pipeline_executable_properties"};
    VkDeviceCreateInfo dc{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, &f}; dc.queueCreateInfoCount = 1, dc.pQueueCreateInfos = &q, dc.enabledExtensionCount = 2, dc.ppEnabledExtensionNames = e;
    VkDevice d; if (int r = vkCreateDevice(pd[0], &dc, nullptr, &d)) return printf("device %d\n", r), 1;
    D(vkCreateDescriptorSetLayout); D(vkCreatePipelineLayout); D(vkCreateShaderModule); D(vkCreateGraphicsPipelines); D(vkGetPipelineExecutablePropertiesKHR); D(vkGetPipelineExecutableStatisticsKHR);
    VkDescriptorSetLayout sets[4];
    auto layout = [&](std::vector<VkDescriptorType> t, VkDescriptorSetLayoutCreateFlags fl) {
        std::vector<VkDescriptorSetLayoutBinding> b; for (uint32_t i = 0; i < t.size(); ++i) b.push_back({i, t[i], 1, VK_SHADER_STAGE_ALL, nullptr});
        VkDescriptorSetLayoutCreateInfo k{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO}; k.flags = fl, k.bindingCount = uint32_t(b.size()), k.pBindings = b.data();
        VkDescriptorSetLayout o; vkCreateDescriptorSetLayout(d, &k, nullptr, &o); return o; };
    const auto S = VK_DESCRIPTOR_TYPE_SAMPLER; const auto T = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE; const auto B = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
    sets[0] = layout({VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, S, S, S, S, S}, 0), sets[1] = layout(std::vector<VkDescriptorType>(8, B), VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR), sets[2] = sets[3] = layout(std::vector<VkDescriptorType>(16, T), 0);
    VkPushConstantRange pc{VK_SHADER_STAGE_ALL, 0, 64};
    VkPipelineLayoutCreateInfo pl{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO}; pl.setLayoutCount = 4, pl.pSetLayouts = sets, pl.pushConstantRangeCount = 1, pl.pPushConstantRanges = &pc;
    VkPipelineLayout lay; vkCreatePipelineLayout(d, &pl, nullptr, &lay);
    auto module = [&](const char* p) { std::ifstream f(p, std::ios::binary); std::string s{std::istreambuf_iterator<char>(f), {}}; VkShaderModuleCreateInfo k{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO}; k.codeSize = s.size(), k.pCode = (const uint32_t*)s.data(); VkShaderModule m{}; if (s.empty() || vkCreateShaderModule(d, &k, nullptr, &m)) printf("module %s\n", p); return m; };
    VkShaderModule vm = module(a[1]);
    for (int i = 2; i < n; ++i) {
        VkPipelineShaderStageCreateInfo st[2]{}; for (auto& s : st) s.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, s.pName = "main";
        st[0].stage = VK_SHADER_STAGE_VERTEX_BIT, st[0].module = vm, st[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT, st[1].module = module(a[i]);
        VkFormat colour = VK_FORMAT_B10G11R11_UFLOAT_PACK32;
        VkPipelineRenderingCreateInfo r{VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO}; r.colorAttachmentCount = 1, r.pColorAttachmentFormats = &colour, r.depthAttachmentFormat = VK_FORMAT_D32_SFLOAT;
        VkPipelineVertexInputStateCreateInfo vi{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
        VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO}; ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        VkPipelineViewportStateCreateInfo vp{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO}; vp.viewportCount = vp.scissorCount = 1;
        VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO}; rs.lineWidth = 1;
        VkPipelineMultisampleStateCreateInfo ms{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO}; ms.rasterizationSamples = VK_SAMPLE_COUNT_4_BIT;
        VkPipelineDepthStencilStateCreateInfo ds{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO}; ds.depthTestEnable = ds.depthWriteEnable = 1, ds.depthCompareOp = VK_COMPARE_OP_GREATER_OR_EQUAL;
        VkPipelineColorBlendAttachmentState ba{}; ba.colorWriteMask = 15;
        VkPipelineColorBlendStateCreateInfo cb{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO}; cb.attachmentCount = 1, cb.pAttachments = &ba;
        VkDynamicState dy[2] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
        VkPipelineDynamicStateCreateInfo dn{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO}; dn.dynamicStateCount = 2, dn.pDynamicStates = dy;
        VkGraphicsPipelineCreateInfo g{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, &r}; g.flags = VK_PIPELINE_CREATE_CAPTURE_STATISTICS_BIT_KHR;
        g.stageCount = 2, g.pStages = st, g.pVertexInputState = &vi, g.pInputAssemblyState = &ia, g.pViewportState = &vp, g.pRasterizationState = &rs, g.pMultisampleState = &ms, g.pDepthStencilState = &ds, g.pColorBlendState = &cb, g.pDynamicState = &dn, g.layout = lay;
        VkPipeline p; if (int x = vkCreateGraphicsPipelines(d, nullptr, 1, &g, nullptr, &p)) { printf("%s: %d\n", a[i], x); continue; }
        VkPipelineInfoKHR pi{VK_STRUCTURE_TYPE_PIPELINE_INFO_KHR}; pi.pipeline = p;
        VkPipelineExecutablePropertiesKHR pr[4]; for (auto& x : pr) x = {VK_STRUCTURE_TYPE_PIPELINE_EXECUTABLE_PROPERTIES_KHR}; uint32_t k = 4;
        vkGetPipelineExecutablePropertiesKHR(d, &pi, &k, pr);
        for (uint32_t j = i == 2 ? 0 : k - 1; j < k; ++j) {
            VkPipelineExecutableInfoKHR ei{VK_STRUCTURE_TYPE_PIPELINE_EXECUTABLE_INFO_KHR}; ei.pipeline = p, ei.executableIndex = j;
            VkPipelineExecutableStatisticKHR s[64]; for (auto& x : s) x = {VK_STRUCTURE_TYPE_PIPELINE_EXECUTABLE_STATISTIC_KHR}; uint32_t m = 64;
            vkGetPipelineExecutableStatisticsKHR(d, &ei, &m, s);
            const char* name = std::strrchr(a[i], '/'); printf("%-22s", j + 1 < k ? "(vertices)" : name ? name + 1 : a[i]);
            for (const char* w : {"VGPRs", "Pre-Sched VGPRs", "Subgroups per SIMD", "Instructions", "Latency", "Inverse Throughput", "VALU", "SALU", "VMEM", "SMEM", "Branches"})
                for (uint32_t x = 0; x < m; ++x) if (!std::strcmp(s[x].name, w)) printf(" %.10s %-5llu", w, (unsigned long long)s[x].value.u64);
            puts("");
        }
    }
    fflush(stdout); _Exit(0);
}
