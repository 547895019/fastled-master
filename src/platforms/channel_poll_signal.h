// ok no namespace fl
#pragma once

/// @file platforms/channel_poll_signal.h
/// @brief Platform dispatch for channel-manager poll wake signals.

#include "platforms/is_platform.h"

/// Section attribute for the poll-signal notify path. Channel drivers invoke
/// it from their transfer-done ISR, so it has to live wherever the ISR is
/// allowed to execute. On ESP32 with CONFIG_RMT_TX_ISR_CACHE_SAFE the RMT TX
/// ISR runs with the flash cache disabled and the chain must be in IRAM;
/// everywhere else it stays a no-op.
#if defined(FL_IS_ESP32) && defined(CONFIG_RMT_TX_ISR_CACHE_SAFE)
#include "esp_attr.h"
#define FL_POLL_SIGNAL_ISR_ATTR IRAM_ATTR
#else
#define FL_POLL_SIGNAL_ISR_ATTR
#endif

#if defined(FL_IS_ESP32)
#include "platforms/esp/32/channel_poll_signal_esp32.h"
#else
#include "platforms/shared/channel_poll_signal.h"
#endif
