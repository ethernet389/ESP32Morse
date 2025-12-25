#pragma once

#include <cstdint>


struct SamplingProfile {
  std::uint32_t sampling_interval_ms;
  std::uint8_t packet_samples_count;
  std::uint32_t max_idle_time_ms; // 0 - infinity

  constexpr std::uint32_t packet_send_interval_ms() const {
    return sampling_interval_ms * packet_samples_count;
  }
};