// The window as a place WebGPU can draw to, on each system SDL knows.
#include <SDL3/SDL.h>
#include <webgpu/webgpu_cpp.h>

wgpu::Surface surfaceOf(const wgpu::Instance& instance, SDL_Window* window) {
    wgpu::SurfaceDescriptor d;
#ifdef __EMSCRIPTEN__
    (void)window;
    wgpu::EmscriptenSurfaceSourceCanvasHTMLSelector s;
    s.selector = "#canvas";
    d.nextInChain = &s;
    return instance.CreateSurface(&d);
#else
    const SDL_PropertiesID p = SDL_GetWindowProperties(window);
    auto pointer = [&](const char* n) { return SDL_GetPointerProperty(p, n, nullptr); };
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
