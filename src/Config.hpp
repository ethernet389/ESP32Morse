#pragma once

#include "MorseDecoding/MorseSampleDecoderTimings.hpp"
#include "Sampling/SamplingProfile.hpp"


namespace config {

// Pins usage
enum Pins : std::uint8_t {
  kButton        = 13,

  kI2CSDA        = 21,
  kI2CSCK        = 22,

  kBuzzerIO      = 23,

  kEncoderCLK    = 25,
  kEncoderDT     = 32,
  kEncoderSW     = 33, 
};

// To prevent interference
static constexpr int kDebounceButtonDelay = 10;
static constexpr int kRotaryEncoderDelay  = 10;

// Transmission Adaptive Sampling
static constexpr std::uint32_t kTimeLimit = 1000;

static constexpr SamplingProfile kIdleSamplingProfile = {
  .sampling_interval_ms = 100,
  .packet_samples_count = 1,
  .max_idle_time_ms = 0
};

static constexpr SamplingProfile kCooldownSamplingProfile = {
  .sampling_interval_ms = 25,
  .packet_samples_count = 8,
  .max_idle_time_ms = 500
};

static constexpr SamplingProfile kActiveSamplingProfile = {
  .sampling_interval_ms = 5,
  .packet_samples_count = 16,
  .max_idle_time_ms = 0
};
 
// Morse decoding timings
static constexpr MorseSampleDecoderTimings kMorseSampleDecoderTimings = {
  .dash_threshold_ms = 200,
  .inter_char_pause_ms = 700
};

// TESTING
inline std::array<std::uint8_t, 6> TEST_GetReceiverMacAddress(std::array<std::uint8_t, 6> my_address) {
  static constexpr std::array<std::uint8_t, 6> firstOption =  {0xf4, 0x65, 0x0b, 0xe5, 0xa9, 0xcc};
  static constexpr std::array<std::uint8_t, 6> secondOption = {0xa4, 0xcf, 0x12, 0x88, 0x39, 0x70};

  if (my_address == firstOption)
    return secondOption;

  return firstOption;
}

} // namespace config