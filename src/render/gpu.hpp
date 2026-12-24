// The graphics card, as this one renderer needs it: frames, memory, pictures, pipelines, passes. Nothing general.
// Two implementations stand behind it, src/render/vulkan/ and src/render/webgpu/; a program is linked with one of them.
// How shaders see the same things: shaders/common.glsl and docs/webgpu.md.
#pragma once
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <memory>
#include <string>
#include <type_traits>
#include <vector>

struct SDL_Window;

// S: stored as sRGB, read and written as light. U: whole numbers. Hdr: red, green and blue as small floats, no alpha.
enum class Format : uint8_t { None, R8, R8U, RG8U, R16, RGBA8, RGBA8S, BGRA8S, Hdr, Depth, Bc7, Bc7S };
constexpr uint32_t bytesOf(Format f) {          // of a texel; Bc7 has blocks of 4 x 4 in 16 bytes: also one
    return f == Format::R8 || f == Format::R8U || f == Format::Bc7 || f == Format::Bc7S ? 1 : f == Format::RG8U || f == Format::R16 ? 2 : 4;
}

struct Buffer { void* handle = nullptr; uint64_t size = 0; explicit operator bool() const { return handle; } };
struct Image {
    void* handle = nullptr;
    Format format = Format::None;
    uint32_t width = 0, height = 0, layers = 1, mips = 1;
    explicit operator bool() const { return handle; }
};
struct Textures { void* handle = nullptr; explicit operator bool() const { return handle; } };     // a set of images for the shaders
struct Pipeline { void* handle = nullptr; explicit operator bool() const { return handle; } };

struct ImageInfo {
    uint32_t width, height, layers = 1, mips = 1;
    Format format;
    int samples = 1;
    bool array = false;                 // a texture...Array in the shader, whatever the number of layers
    bool target = false;                // drawn into
};
struct Part { uint32_t layer = 0, mip = 0, x = 0, y = 0, width = 0, height = 0; };                 // of an image

// Memory for this frame only: `map` is where to write, `first` the place of the first T counted from the start of the buffer.
// Shaders get the whole buffer, so `first` goes into the draw as its first vertex or instance.
template <class T> struct Slice { T* map; Buffer buffer; uint32_t first; };

struct Shader {                         // what the build made of a file in shaders/
    const void* code = nullptr;
    size_t bytes = 0;
    Shader() = default;
    template <class T, size_t N> Shader(const T (&a)[N]) : code(a), bytes(sizeof a) {}
};
enum class Compare : uint8_t { Always, Less, Greater, Equal };      // Less and Greater: or equal
struct PipelineInfo {
    Shader vert, frag;                  // without frag, and with no colour, it writes depth only
    int buffers = 0;                    // how many use() will bind
    Textures textures[2];               // the sets it will be used with, or others of the same formats
    Format colour = Format::None, depth = Format::None;
    int samples = 1;
    bool write = true, blend = false;   // depth; premultiplied alpha
    Compare compare = Compare::Greater;
    float bias = 0;                     // of depth
    // Triangles that run clockwise on the screen are gl_FrontFacing. Both sides are drawn.
};
struct Pass {
    const Image* colour = nullptr;
    const Image* resolve = nullptr;     // where the samples of `colour` are averaged into; they themselves are not kept
    const Image* depth = nullptr;
    bool clear = true;                  // colour to black; else what was there does not matter
    float far = 0;                      // depth is cleared to this
    bool keepDepth = false;
};

class Gpu {
public:
    Gpu();
    ~Gpu();
    Gpu(const Gpu&) = delete;
    // Draws to a window, or with none to an image that can be read back.
    void init(SDL_Window* window, uint32_t width, uint32_t height, bool validate);
    static uint64_t windowFlags();                      // what SDL_CreateWindow needs for it

    // A frame. begin() returns false when there is nothing to draw to (minimised or resizing).
    bool begin();
    void end();
    void stamp(const char* name);                       // GPU time since the previous stamp goes to `name`; between passes
    struct Timing { const char* name; double ms; };
    std::vector<Timing> timings;                        // of the newest finished frame
    double gpuMs = 0;

    // Making things: any time after init(). Destroying: any time too, it waits until no frame uses them.
    Buffer buffer(uint64_t size);
    Image image(const ImageInfo& i);
    Textures textures(std::initializer_list<const Image*> images);      // binding 0, 1, ... of a set
    Pipeline pipeline(const PipelineInfo& p);
    void destroy(Buffer& b);
    void destroy(Image& i);
    void destroy(Textures& t);
    void destroy(Pipeline& p);

    // Filling them: outside passes, and within a frame before the first pass that reads them. The data is copied at once.
    // Whole multiples of 4 bytes for buffers.
    void write(const Buffer& b, uint64_t at, const void* data, uint64_t bytes);
    void write(const Image& i, const Part& p, const void* data, uint64_t bytes);
    // Memory for this frame; aligned so that `first` is a whole number.
    template <class T> Slice<T> alloc(size_t n) {
        const Raw r = take(n * sizeof(T), sizeof(T));
        return {reinterpret_cast<T*>(r.map), r.buffer, uint32_t(r.at / sizeof(T))};
    }

    // The block called `frame` in shaders/common.glsl, for every draw from here on; before the first pass that needs it.
    void frameBlock(const void* data, size_t bytes);
    void pass(const Pass& p);                           // covers the whole of its images
    void endPass();
    // In a pass. Buffers are set 1 of the shader, bindings 0, 1, ...; texture sets are sets 2 and 3 (an empty one is left out).
    // An image being drawn to may not be in them, used or not.
    void use(const Pipeline& p, std::initializer_list<const Buffer*> buffers = {}, std::initializer_list<Textures> textures = {});
    template <class T> void constants(const T& t) {     // the shader's push constants, for the draws that follow; after use()
        static_assert(sizeof(T) <= kConstants && sizeof(T) % 4 == 0 && std::is_trivially_copyable_v<T>);
        constants(&t, sizeof t);
    }
    void draw(uint32_t vertices, uint32_t instances = 1, uint32_t firstVertex = 0, uint32_t firstInstance = 0);
    void indices(const Buffer& b, bool small = false);  // small: 16 bits each
    void drawIndexed(uint32_t count, uint32_t instances = 1, uint32_t firstIndex = 0, int32_t vertex = 0, uint32_t firstInstance = 0);

    std::vector<uint8_t> readBack(const Image* of = nullptr);       // RGBA: a picture that was made as a target; without one the last frame, when there is no window
    void waitIdle();

    Image target;                                       // what this frame ends up in
    uint64_t frame = 0;
    std::string name;
    bool small = false;                                 // no graphics card of its own: spare it
    uint32_t mostLayers = 256;                          // in an image
    uint64_t mostBytes = 1ull << 27;                    // in a buffer that shaders read
    bool bc7 = false;                                   // it can read Format::Bc7 and Bc7S; without, no such image may be made
    static constexpr size_t kConstants = 64;

private:
    struct Raw { uint8_t* map; Buffer buffer; uint64_t at; };
    Raw take(uint64_t bytes, uint64_t align);
    void constants(const void* data, size_t bytes);
    struct Impl;
    std::unique_ptr<Impl> i_;
};
