#pragma once

#include <queue>
#include <cstdint>
#include <functional>

#include "Package.hpp"

#include "../TimeProvider.hpp"


class SampleReceiver {
 public:
  using SampleCallback = std::function<void(std::uint8_t, std::uint32_t)>;
  using TimeLimitExceededCallback = std::function<void()>;

 public:
  SampleReceiver(std::uint32_t time_limit, TimeProvider time_provider)
    : _time_limit(time_limit)
    , _last_time_updated(time_provider())
    , _time_provider(std::move(time_provider))
  {}

  void SetSampleCallback(SampleCallback sample_callback) {
    _sample_callback = std::move(sample_callback);
  }

  void SetTimeLimit(std::uint32_t time_limit) {
    _time_limit = time_limit;
  }

  void SetTimeLimitExceededCallback(TimeLimitExceededCallback callback) {
    _time_limit_exceeded_callback = std::move(callback);
  }

 public:
  void Update() {
    std::uint32_t current_time = _time_provider();

    if (_time_limit_exceeded_callback && (current_time - _last_time_updated > _time_limit)) {
      _time_limit_exceeded_callback();
      _last_time_updated = _time_provider();
    }

    if (_package_queue.empty())
      return;

    _last_time_updated = current_time;

    // Check if sample should be played
    if (_sample_is_playing) {
      auto played_time = current_time - _current_sample_start_time;

      _sample_is_playing = (played_time < _package_queue.front().sample_interval_ms);

      if (_sample_is_playing)
        return;
    }

    // If not then take new sample
    if (_current_sample_index >= _package_queue.front().samples_count) {
      _package_queue.pop();
      _current_sample_index = 0;

      if (_package_queue.empty())
        return;
    }

    // An d invoke callback with sample value and duration
    std::uint8_t sample = _package_queue.front().samples[_current_sample_index];

    std::uint32_t duration;
    if (_current_sample_index + 1 >= _package_queue.front().samples_count) {
      duration = _package_queue.front().last_sample_duration_ms();
    }
    else {
      duration = _package_queue.front().sample_interval_ms;
    }

    if (_sample_callback) {
      _sample_callback(sample, duration);
    }

    _current_sample_start_time = current_time;
    _sample_is_playing = true;
    ++_current_sample_index;
  }

  void ReceivePackage(Package package) {
    if (package.samples_count == 0)
      return;

    _package_queue.push(std::move(package));
  }

 private:
  std::queue<Package> _package_queue = {};

  std::uint32_t _time_limit = UINT32_MAX;
  std::uint32_t _last_time_updated = 0;

  std::uint32_t _current_sample_index = 0;
  std::uint32_t _current_sample_start_time = 0;
  bool _sample_is_playing = false;

  SampleCallback _sample_callback;
  TimeLimitExceededCallback _time_limit_exceeded_callback;

  TimeProvider _time_provider;
};