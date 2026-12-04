// ok no namespace fl
// allow-include-after-namespace
#pragma once

// IWYU pragma: private

/// @file platforms/esp/32/semaphore_esp32.h
/// @brief ESP32 FreeRTOS semaphore implementation
///
/// This header provides ESP32-specific semaphore implementations using FreeRTOS semaphores.
/// Provides both counting semaphores and binary semaphores for thread synchronization.

#include "fl/stl/assert.h"
#include "fl/stl/cstddef.h"
#include "fl/stl/int.h"

// CRITICAL: Include <chrono> BEFORE opening namespace to avoid polluting std::
// IWYU pragma: begin_keep
#include <chrono>  // ok include
#include "fl/stl/noexcept.h"
// IWYU pragma: end_keep

// release() is reached from transfer-done ISRs (ChannelPollSignal::notify on
// the channel manager wake path). With CONFIG_RMT_TX_ISR_CACHE_SAFE the RMT TX
// ISR runs with the flash cache disabled, so the <1> (binary) instance's
// release() must be in IRAM; see the explicit specialisation in
// semaphore_esp32.cpp.hpp for why only that instance is placed there.
#if defined(CONFIG_RMT_TX_ISR_CACHE_SAFE)
#include "esp_attr.h"
#define FL_SEMAPHORE_ISR_ATTR IRAM_ATTR
#else
#define FL_SEMAPHORE_ISR_ATTR
#endif

namespace fl {
namespace platforms {

// Forward declaration
template<ptrdiff_t LeastMaxValue>
class CountingSemaphoreESP32;

// Platform implementation aliases for ESP32
template<ptrdiff_t LeastMaxValue = 1>
using counting_semaphore = CountingSemaphoreESP32<LeastMaxValue>;

using binary_semaphore = CountingSemaphoreESP32<1>;

/// @brief ESP32 FreeRTOS counting semaphore wrapper
///
/// This class provides a counting semaphore implementation using FreeRTOS primitives.
/// Compatible with the C++20 std::counting_semaphore interface.
///
/// @tparam LeastMaxValue The maximum value the semaphore can hold
template<ptrdiff_t LeastMaxValue = 1>
class CountingSemaphoreESP32 {
private:
    void* mHandle;  // SemaphoreHandle_t (opaque pointer to avoid including FreeRTOS headers)

public:
    /// @brief Construct a counting semaphore with an initial count
    /// @param desired Initial count (must be >= 0 and <= LeastMaxValue)
    explicit CountingSemaphoreESP32(ptrdiff_t desired) FL_NO_EXCEPT;

    ~CountingSemaphoreESP32();

    // Non-copyable and non-movable
    CountingSemaphoreESP32(const CountingSemaphoreESP32&) = delete;
    CountingSemaphoreESP32& operator=(const CountingSemaphoreESP32&) = delete;
    CountingSemaphoreESP32(CountingSemaphoreESP32&&) = delete;
    CountingSemaphoreESP32& operator=(CountingSemaphoreESP32&&) = delete;

    /// @brief Increment the semaphore count by update
    /// @note On ESP32 this is ISR-aware and uses xSemaphoreGiveFromISR()
    ///       plus portYIELD_FROM_ISR() when called from interrupt context.
    /// @param update Number to add to the count (default 1)
    void release(ptrdiff_t update = 1) FL_NO_EXCEPT;

    /// @brief Decrement the semaphore count, blocking if count is 0
    void acquire() FL_NO_EXCEPT;

    /// @brief Try to decrement the semaphore count without blocking
    /// @return true if successful, false if count was 0
    bool try_acquire() FL_NO_EXCEPT;

    /// @brief Try to acquire with a timeout
    /// @tparam Rep Duration representation type
    /// @tparam Period Duration period type
    /// @param rel_time Maximum time to wait
    /// @return true if acquired within timeout, false otherwise
    template<class Rep, class Period>
    bool try_acquire_for(const std::chrono::duration<Rep, Period>& rel_time) FL_NO_EXCEPT;  // okay std namespace

    /// @brief Try to acquire with a millisecond timeout.
    bool try_acquire_for_ms(fl::u32 timeout_ms) FL_NO_EXCEPT;

    /// @brief Try to acquire until an absolute time point
    /// @tparam Clock Clock type
    /// @tparam Duration Duration type
    /// @param abs_time Absolute time point to wait until
    /// @return true if acquired before timeout, false otherwise
    template<class Clock, class Duration>
    bool try_acquire_until(const std::chrono::time_point<Clock, Duration>& abs_time) FL_NO_EXCEPT;  // okay std namespace

    /// @brief Get the maximum value the semaphore can hold
    /// @return LeastMaxValue
    static constexpr ptrdiff_t max() FL_NO_EXCEPT {
        return LeastMaxValue;
    }
};

#if defined(CONFIG_RMT_TX_ISR_CACHE_SAFE)
// The <1> (binary) instance is the wait primitive behind
// ChannelPollSignalESP32, which the RMT TX-done ISR notifies, so its
// release() has to be in IRAM. This is an explicit specialisation rather than
// an attribute on the primary template: IRAM_ATTR derives its section name
// from __COUNTER__, and an attribute on the primary template would put all six
// instantiations into one .iram1.N input section, where the linker places the
// literals after the last function and Xtensa l32r (backward-only) cannot
// reach them. The attribute is written here, on the declaration, once; the
// definition in semaphore_esp32.cpp.hpp must not repeat it.
template<>
FL_SEMAPHORE_ISR_ATTR
void CountingSemaphoreESP32<1>::release(ptrdiff_t update) FL_NO_EXCEPT;
#endif

// Define FASTLED_MULTITHREADED for ESP32 (has FreeRTOS)
#ifndef FASTLED_MULTITHREADED
#define FASTLED_MULTITHREADED 1
#endif

} // namespace platforms
} // namespace fl
