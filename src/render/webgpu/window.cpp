// The window as a place WebGPU can draw to, on each system SDL knows.
#include <SDL3/SDL.h>
#ifdef __APPLE__
#include <SDL3/SDL_metal.h>
#endif
#include <webgpu/webgpu_cpp.h>

wgpu::Surface surfaceOf(const wgpu::Instance& instance, SDL_Window* window) {
    wgpu::SurfaceDescriptor d;
#ifdef __EMSCRIPTEN__
    (void)window;
    wgpu::EmscriptenSurfaceSourceCanvasHTMLSelector s;
    s.selector = "#canvas";
    d.nextInChain = &s;
    return instance.CreateSurface(&d);
#elif defined(__APPLE__)
    // The view and its layer stay as long as the window. Both belong to the main thread, and so does whoever calls this.
    static SDL_MetalView view = SDL_Metal_CreateView(window);
    wgpu::SurfaceSourceMetalLayer s;
    s.layer = view ? SDL_Metal_GetLayer(view) : nullptr;
    d.nextInChain = &s;
    return s.layer ? instance.CreateSurface(&d) : nullptr;
#else
    const SDL_PropertiesID p = SDL_GetWindowProperties(window);
    auto pointer = [&](const char* n) { return SDL_GetPointerProperty(p, n, nullptr); };
#ifdef _WIN32
    if (void* hwnd = pointer(SDL_PROP_WINDOW_WIN32_HWND_POINTER)) {
        wgpu::SurfaceSourceWindowsHWND s;
        s.hwnd = hwnd, s.hinstance = pointer(SDL_PROP_WINDOW_WIN32_INSTANCE_POINTER);
        d.nextInChain = &s;
        return instance.CreateSurface(&d);
    }
#endif
    if (void* display = pointer(SDL_PROP_WINDOW_WAYLAND_DISPLAY_POINTER)) {
        wgpu::SurfaceSourceWaylandSurface s;
        s.display = display, s.surface = pointer(SDL_PROP_WINDOW_WAYLAND_SURFACE_POINTER);
        d.nextInChain = &s;
        return instance.CreateSurface(&d);
    }
    if (void* display = pointer(SDL_PROP_WINDOW_X11_DISPLAY_POINTER)) {
        wgpu::SurfaceSourceXlibWindow s;
        s.display = display, s.window = uint64_t(SDL_GetNumberProperty(p, SDL_PROP_WINDOW_X11_WINDOW_NUMBER, 0));
        d.nextInChain = &s;
        return instance.CreateSurface(&d);
    }
    return nullptr;
#endif
}
