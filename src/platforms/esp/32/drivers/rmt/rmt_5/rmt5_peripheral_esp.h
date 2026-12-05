/// @file rmt5_peripheral_esp.h
/// @brief Real ESP32 RMT5 peripheral interface (thin header)
///
/// This header provides a thin interface to the ESP32 RMT5 hardware.
/// All implementation details and ESP-IDF dependencies are in the .cpp file.
///
/// ## Design Philosophy
///
/// This implementation follows the "thin wrapper" pattern:
/// - NO business logic (pure delegation to ESP-IDF)
/// - NO state validation beyond what ESP-IDF provides
/// - NO performance overhead (inline-able calls)
/// - ALL logic stays in ChannelEngineRMT (testable via mock)
///
/// ## Thread Safety
///
/// Thread safety is inherited from ESP-IDF RMT driver:
/// - createTxChannel() NOT thread-safe (call once per channel)
/// - transmit() can be called from ISR context (ISR-safe)
/// - Other methods NOT thread-safe (caller synchronizes)
///
/// ## Error Handling
///
/// All methods return bool for success/failure:
/// - true: Operation succeeded (ESP_OK)
/// - false: Operation failed (any ESP-IDF error code)
///
/// Detailed error codes are NOT propagated through the interface.
/// The ChannelEngineRMT logs errors internally for debugging.

#pragma once

// IWYU pragma: private

#include "platforms/esp/is_esp.h"

#ifdef FL_IS_ESP32

#include "platforms/esp/32/feature_flags/enabled.h"

#if FASTLED_RMT5

#include "platforms/esp/32/drivers/rmt/rmt_5/irmt5_peripheral.h"
#include "fl/chipsets/led_timing.h"
#include "fl/stl/singleton.h"
#include "fl/stl/noexcept.h"

// rmt_symbol_word_t for flExpandPixelsToSymbols below. IDF 6 moved the HAL
// types into esp_hal_rmt; older releases keep them in hal.
#include "hal/rmt_types.h"

namespace fl {
namespace detail {

// Forward declaration for Singleton friendship
class Rmt5PeripheralESPImpl;

//=============================================================================
// Real Hardware Peripheral Interface
//=============================================================================

/// @brief Real ESP32 RMT5 peripheral interface
///
/// Thin wrapper around ESP-IDF RMT5 APIs. All methods delegate
/// directly to ESP-IDF with minimal overhead.
///
/// This is an abstract interface - use instance() to access the singleton.
class Rmt5PeripheralESP : public IRMT5Peripheral {
public:
    /// @brief Get the singleton instance
    /// @return Reference to the singleton peripheral
    ///
    /// Mirrors the hardware constraint that there is only one RMT peripheral
    /// (though multiple channels can be created).
    static Rmt5PeripheralESP& instance() FL_NO_EXCEPT;

    /// @brief Destructor - cleanup is handled by implementation
    ~Rmt5PeripheralESP() override;

    // Prevent copying (singleton pattern)
    Rmt5PeripheralESP(const Rmt5PeripheralESP&) = delete;
    Rmt5PeripheralESP& operator=(const Rmt5PeripheralESP&) = delete;

    //=========================================================================
    // IRMT5Peripheral Interface Implementation
    //=========================================================================

    bool createTxChannel(const Rmt5ChannelConfig& config,
                         void** out_handle) FL_NO_EXCEPT override = 0;
    bool deleteChannel(void* channel_handle) FL_NO_EXCEPT override = 0;
    bool enableChannel(void* channel_handle) FL_NO_EXCEPT override = 0;
    bool disableChannel(void* channel_handle) FL_NO_EXCEPT override = 0;
    bool transmit(void* channel_handle, void* encoder_handle,
                  const u8* buffer, size_t buffer_size) FL_NO_EXCEPT override = 0;
    bool waitAllDone(void* channel_handle, u32 timeout_ms) FL_NO_EXCEPT override = 0;
    void* createEncoder(const ChipsetTiming& timing,
                        u32 resolution_hz) FL_NO_EXCEPT override = 0;
    void* createPreEncodedEncoder(const ChipsetTiming& timing,
                                  u32 resolution_hz) FL_NO_EXCEPT override = 0;
    void deleteEncoder(void* encoder_handle) FL_NO_EXCEPT override = 0;
    bool resetEncoder(void* encoder_handle) FL_NO_EXCEPT override = 0;
    bool registerTxCallback(void* channel_handle,
                            Rmt5TxDoneCallback callback,
                            void* user_ctx) FL_NO_EXCEPT override = 0;
    void configureLogging() FL_NO_EXCEPT override = 0;
    bool syncCache(void* buffer, size_t size) FL_NO_EXCEPT override = 0;
    u8* allocateDmaBuffer(size_t size) FL_NO_EXCEPT override = 0;
    void freeDmaBuffer(u8* buffer) FL_NO_EXCEPT override = 0;
    u32 getPinRouting(int pin) FL_NO_EXCEPT override = 0;
    bool rebindTxPin(void* channel_handle, int pin) FL_NO_EXCEPT override = 0;

protected:
    /// @brief Protected constructor for singleton
    Rmt5PeripheralESP() = default;
};

/// @brief Expand a pixel byte buffer into pre-built RMT symbols
/// @param timing Chipset timing parameters (T1, T2, T3, RESET)
/// @param resolution_hz Channel clock resolution (must match channel config)
/// @param pixels Pixel byte buffer (RGB/GRB)
/// @param pixel_bytes Size of the pixel buffer in bytes
/// @param out_symbols Destination symbol array
/// @param out_capacity_symbols Capacity of out_symbols in symbols
/// @return Number of symbols written (pixel_bytes*8 + 1 RESET symbol), or 0 on error
///
/// Task-side helper for the pre-encoded transmission mode. Uses the exact
/// same tick math and rounding as the bytes encoder, so the emitted waveform
/// is bit-for-bit identical to the non-pre-encoded path. The RESET symbol is
/// appended so the ISR-side encoder only performs one verbatim copy pass.
size_t flExpandPixelsToSymbols(const ChipsetTiming& timing, u32 resolution_hz,
                               const u8* pixels, size_t pixel_bytes,
                               rmt_symbol_word_t* out_symbols,
                               size_t out_capacity_symbols) FL_NO_EXCEPT;

} // namespace detail
} // namespace fl

#endif // FASTLED_RMT5
#endif // FL_IS_ESP32
