// IWYU pragma: private

#include "platforms/wasm/is_wasm.h"

#ifdef FL_IS_WASM

// IWYU pragma: begin_keep
#include <emscripten.h>
#include <emscripten/emscripten.h> // Include Emscripten headers
#include <emscripten/html5.h>
#include <emscripten/val.h>
// IWYU pragma: end_keep

// IWYU pragma: begin_keep
#include "fl/stl/map.h"  // ok include
// IWYU pragma: end_keep

#include "platforms/wasm/engine_listener.h"
#include "platforms/wasm/active_strip_data.h"
#include "platforms/wasm/js.h"
#include "platforms/wasm/js_bindings.h"
#include "fl/math/screenmap.h"   // for ScreenMap + vec2f (auto-default layout)
#include "fl/stl/vector.h"       // for fl::vector

namespace fl {

// Forward declaration of internal screenmap update function from js_bindings.cpp
// This is not part of the public API - it's an internal implementation detail
// used by the WASM-specific listener to push screenmap updates to JavaScript
void _jsSetCanvasSize(int cledcontoller_id, const ScreenMap &screenmap);

// Note: Having trouble getting this into a cpp file.
void EngineListener::Init() { Singleton<EngineListener>::instance(); }

EngineListener::EngineListener() { EngineEvents::addListener(this); }
EngineListener::~EngineListener() { EngineEvents::removeListener(this); }

void EngineListener::onEndFrame() {
    ActiveStripData &active_strips = ActiveStripData::Instance();
    jsOnFrame(active_strips);
}

void EngineListener::onStripAdded(CLEDController *strip, u32 num_leds) {
    // Use ActiveStripData's IdTracker for consistent ID management
    ActiveStripData &active_strips = ActiveStripData::Instance();
    int id = active_strips.getIdTracker().getOrCreateId(strip);
    jsOnStripAdded(id, num_leds);

    // Auto-register a default horizontal-line ScreenMap so sketches that don't
    // explicitly call .setScreenMap() still render in the WASM viewer. If the
    // user calls .setScreenMap() afterwards, onCanvasUiSet() will overwrite
    // this entry in ActiveStripData with the user-provided layout.
    //
    // Multi-strip layout: stack horizontal strips on parallel rows, separated
    // vertically by FASTLED_WASM_STRIP_ROW_SPACING units. Strip with id=k →
    // y = k * spacing. Avoids the "all strips at y=0" bug where multiple
    // strips would overlap pixel-for-pixel, and keeps bloom halos from rows
    // bleeding into each other.
    #ifndef FASTLED_WASM_STRIP_ROW_SPACING
    #define FASTLED_WASM_STRIP_ROW_SPACING 4.0f
    #endif
    if (!active_strips.hasScreenMap(id)) {
        const u32 n = num_leds;
        const float y_row = static_cast<float>(id) * FASTLED_WASM_STRIP_ROW_SPACING;
        fl::vector<vec2f> coords;
        coords.reserve(n);
        for (u32 i = 0; i < n; ++i) {
            coords.push_back(vec2f{static_cast<float>(i), y_row});
        }
        ScreenMap default_map(coords.data(), n, 0.2f);   // small dots, minimal bloom halo
        active_strips.updateScreenMap(id, default_map);  // store in ActiveStripData
        _jsSetCanvasSize(id, default_map);               // broadcast to JS
    }
}

void EngineListener::onCanvasUiSet(CLEDController *strip,
                                   const ScreenMap &screenmap) {
    // WASM-specific listener: Push screenmap updates to JavaScript
    // This eliminates the need for per-frame polling on the JS side
    ActiveStripData &active_strips = ActiveStripData::Instance();
    int controller_id = active_strips.getIdTracker().getOrCreateId(strip);
    _jsSetCanvasSize(controller_id, screenmap);
}

} // namespace fl

#endif // FL_IS_WASM
