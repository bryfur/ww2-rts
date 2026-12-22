// Asks the browser for its graphics card and then starts the game. Everything here runs in the worker the game lives in.
#include <emscripten.h>

EM_JS_DEPS(ww2, "$WebGPU,$UTF8ToString");
// The features and limits are those of src/render/webgpu/gpu.cpp; docs/webgpu.md says who has them.
EM_JS(void, ww2_ask, (), {
    (async () => {
        const say = m => { throw new Error(m); };
        if (!self.navigator.gpu) say('This browser has no WebGPU.');
        const a = await navigator.gpu.requestAdapter({ powerPreference: 'high-performance' });
        if (!a) say('This browser finds no graphics card for WebGPU.');
        const want = ['float32-filterable', 'rg11b10ufloat-renderable', 'texture-compression-bc', 'timestamp-query'].filter(f => a.features.has(f));
        const d = await a.requestDevice({ requiredFeatures: want, requiredLimits: {
            maxTextureArrayLayers: Math.min(a.limits.maxTextureArrayLayers, 2048),
            maxTextureDimension2D: Math.min(a.limits.maxTextureDimension2D, 16384),
            maxBufferSize: Math.min(a.limits.maxBufferSize, 2 ** 30),
            maxStorageBufferBindingSize: Math.min(a.limits.maxStorageBufferBindingSize, 2 ** 30 - 4) } });
        let n = 0;
        d.addEventListener('uncapturederror', e => { if (n++ < 20) err("validation: " + e.error.message); });
        d.lost.then(l => { if (l.reason != 'destroyed') err('ww2: The browser has lost the graphics card, or taken it away.\nReload the page; what was saved is kept.\n' + l.message), _ww2_lost(); });
        Module.ww2Device = d;
        Module.ww2Card = ((a.info.description || a.info.device || a.info.architecture) + ' ' + a.info.vendor).trim();
        out('WebGPU: ' + Module.ww2Card + '; ' + want.join(', ') + '; ' + d.limits.maxTextureArrayLayers + ' layers');
        _ww2_start();
    })().catch(e => { console.error(e); err('ww2: ' + (e.message || e)); });
});

static void (*start)() = nullptr;
extern "C" EMSCRIPTEN_KEEPALIVE void ww2_start() { start(); }
extern "C" EMSCRIPTEN_KEEPALIVE void ww2_lost() { emscripten_cancel_main_loop(); }        // every further frame would only throw
void ww2Device(void (*then)()) { start = then, ww2_ask(); }
