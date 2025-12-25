#pragma once

#include <queue>
#include <cstdint>
#include <functional>
#include <utility>

#include "../Sampling/Package.hpp"
#include "../TimeProvider.hpp"

#include "MorseSampleDecoderTimings.hpp"


class MorseSampleDecoder {
 public:
  enum Signal {
    kDot,
    kDash,
  };

 public:
  using SignalCallback = std::function<void(Signal)>;
  using PauseCallback = std::function<void()>;

 private:
  struct SignalSegment {
    bool is_signal;
    std::uint32_t start_ms;
    std::uint32_t end_ms;
  };

 public:
  MorseSampleDecoder(MorseSampleDecoderTimings timings, TimeProvider time_provider)
    : _timings(std::move(timings))
    , _time_provider(std::move(time_provider))
  {}

 public:
  void SetSignalCallback(SignalCallback callback) {
    _signal_callback = std::move(callback);
  }

  void SetPauseCallback(PauseCallback callback) {
    _pause_callback = std::move(callback);
  }

  void SetSampleDecoderTimings(MorseSampleDecoderTimings timings) {
    _timings = std::move(timings);
  }

  const MorseSampleDecoderTimings& GetSampleDecoderTimings() const {
    return _timings;
  }

 public:
  void Update() {
    std::uint32_t current_time = _time_provider();
    
    CheckForPauseTimeout(current_time);

    while (!_segments_queue.empty()) {
      ProcessSegment(_segments_queue.front());
      _segments_queue.pop();
    }
  }

  void ReceivePackage(const Package& package) {
    if (package.samples_count == 0) {
      return;
    }

    std::uint32_t current_time = package.timestamp_ms;
    
    for (std::uint32_t i = 0; i < package.samples_count; ++i) {
      bool current_value = (package.samples[i] == 1);

      std::uint32_t sample_end_time = current_time + package.sample_interval_ms;
      
      ProcessSample(current_value, current_time, sample_end_time);
      current_time += package.sample_interval_ms;
    }

    bool current_value = (package.samples[package.samples_count - 1] == 1);

    std::uint32_t sample_end_time 
      = std::max(package.last_sample_end_ms, current_time);

    ProcessSample(current_value, current_time, sample_end_time);
  }

  void Reset() {
    if (_last_sample_time >= _current_segment_start) {
      _segments_queue.push(SignalSegment{
          .is_signal = (_last_sample_value == 1),
          .start_ms = _current_segment_start,
          .end_ms = _last_sample_time
      });
    }
    
    while (!_segments_queue.empty()) {
      ProcessSegment(_segments_queue.front());
      _segments_queue.pop();
    }
    
    _last_sample_value = 2;
    _current_segment_start = 0;
    _last_sample_time = 0;
    _last_signal_end_time = 0;
    _pause_processed = false;
  }

 private:
  void ProcessSample(bool value, std::uint32_t start_time, std::uint32_t end_time) {
    if (end_time < start_time) {
      end_time = start_time;
    }
    
    if (_last_sample_value == 2) {
      _current_segment_start = start_time;
      _last_sample_value = value ? 1 : 0;
      _last_sample_time = end_time;
      return;
    }
    
    if ((value ? 1 : 0) != _last_sample_value) {
      if (_last_sample_time >= _current_segment_start) {
        _segments_queue.push(SignalSegment{
            .is_signal = (_last_sample_value == 1),
            .start_ms = _current_segment_start,
            .end_ms = _last_sample_time
        });
      }
      
      _current_segment_start = start_time;
      _last_sample_value = value ? 1 : 0;
    }
    
    _last_sample_time = end_time;
  }

  void ProcessSegment(const SignalSegment& segment) {
    std::uint32_t duration = segment.end_ms - segment.start_ms;
    
    if (segment.is_signal) {
      HandleSignal(duration);
    } 
    else {
      HandlePause(duration);
    }
  }

  void HandleSignal(std::uint32_t duration) {
    bool is_dash = (duration >= _timings.dash_threshold_ms);
    
    if (_signal_callback) {
      _signal_callback(is_dash ? Signal::kDash : Signal::kDot);
    }
    
    _last_signal_end_time = _time_provider();
    _pause_processed = false;
  }

  void HandlePause(std::uint32_t duration) {
    Serial.printf("DEBUG1: %i %i\n", duration, _timings.inter_char_pause_ms);
    if (duration >= _timings.inter_char_pause_ms) {
      ProcessPause();
    }
  }

  void ProcessPause() {
    if (_pause_callback && !_pause_processed) {
      _pause_callback();
      _pause_processed = true;
    }
  }

  void CheckForPauseTimeout(std::uint32_t current_time) {
    if (_last_signal_end_time == 0) {
      return;
    }
    
    std::uint32_t pause_duration = current_time - _last_signal_end_time;
    
    if (pause_duration >= _timings.inter_char_pause_ms) {
      ProcessPause();
    }
  }

 private:
  MorseSampleDecoderTimings _timings;

  std::queue<SignalSegment> _segments_queue = {};
  

  std::uint8_t _last_sample_value = 2;
  std::uint32_t _current_segment_start = 0;
  std::uint32_t _last_sample_time = 0;
  

  std::uint32_t _last_signal_end_time = 0;
  
  bool _pause_processed = false;
  
  SignalCallback _signal_callback;
  PauseCallback _pause_callback;
  
  TimeProvider _time_provider;
};