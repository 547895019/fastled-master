// ok no namespace fl
#pragma once

// IWYU pragma: private
// IWYU pragma: always_include "platforms/esp/32/drivers/rmt/rmt_5/isr_attr.h"

/// @file isr_attr.h
/// @brief Section attribute for code reachable from the RMT TX ISR.
///
/// ESP-IDF's CONFIG_RMT_TX_ISR_CACHE_SAFE registers the RMT TX interrupt with
/// ESP_INTR_FLAG_IRAM, so the ISR runs while the flash cache is disabled
/// (NVS writes, flash erase, OTA). Everything the ISR reaches must then live
/// in IRAM and everything it dereferences must live in internal RAM; the
/// stock FL_IRAM is a no-op in the unity RMT5 TU (led_sysdefs_esp32.h is not
/// on its include chain), which leaves the encoder callbacks and the
/// TX-done notify chain in flash and faults with IllegalInstruction.
///
/// FL_RMT_ISR_ATTR resolves to IRAM_ATTR when the cache-safe option is on and
/// collapses to FL_IRAM otherwise, so builds that do not enable the option
/// are byte-for-byte unchanged.

#include "fl/stl/compiler_control.h"

#if defined(FL_IS_ESP32) && defined(CONFIG_RMT_TX_ISR_CACHE_SAFE)
#include "esp_attr.h"
#define FL_RMT_ISR_ATTR IRAM_ATTR
#else
#define FL_RMT_ISR_ATTR FL_IRAM
#endif
