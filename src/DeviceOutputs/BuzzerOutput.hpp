#pragma once

#include <cstdint>

#include <Arduino.h>


class BuzzerOutput {
 public:
  BuzzerOutput(std::uint8_t buzzer_pin)
    : _buzzer_pin(buzzer_pin)
  {}

 public:
  void Play(int frequency) {
    if (frequency <= 0) {
      Stop();
      return;
    }

    if (_is_playing && (_last_used_frequency == frequency))
      return;

    tone(_buzzer_pin, frequency);

    _last_used_frequency = frequency;
    _is_playing = true;
  }

  bool IsPlaying() const {
    return _is_playing;
  }

  void Stop() {
    if (!_is_playing)
      return;

    noTone(_buzzer_pin);

    _last_used_frequency = 0;
    _is_playing = false;
  }

 private:
  std::uint8_t _buzzer_pin = static_cast<std::uint8_t>(-1);

  int _last_used_frequency = 0;
  bool _is_playing = false;
};