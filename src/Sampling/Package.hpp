#pragma once

#include <array>
#include <cstdint>


struct Package {
  std::uint32_t timestamp_ms;
  std::uint32_t last_sample_end_ms;
  std::uint16_t sample_interval_ms;
  std::uint8_t samples_count;
  std::array<std::uint8_t, 16> samples;

  constexpr std::uint16_t last_sample_duration_ms() const {
    return last_sample_end_ms 
      - timestamp_ms
      - (samples_count - 1) * sample_interval_ms;
  }
};
