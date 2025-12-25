#pragma once

#include <array>
#include <cstdint>
#include <utility>
#include <functional>

#include "Package.hpp"
#include "SamplingProfile.hpp"

#include "../TimeProvider.hpp"


class ThreeStateAdaptiveSampler {
 public:
  using StateListener   = std::function<std::uint8_t()>;
  using PackageCallback = std::function<void(const Package&)>;
  
  enum State {
    kIdle     = 0,
    kCooldown = 1,
    kActive   = 2,
  };

  struct StateNode {
    SamplingProfile current_profile;
    State next_state;
  };

 public:
  ThreeStateAdaptiveSampler(
    SamplingProfile idle_profile,
    SamplingProfile cooldown_profile,
    SamplingProfile active_profile,
    TimeProvider time_provider
  ) 
    : _time_provider(std::move(time_provider))
  {
    _state_machine[State::kIdle]     = { idle_profile, State::kIdle };
    _state_machine[State::kCooldown] = { cooldown_profile, State::kIdle };
    _state_machine[State::kActive]   = { active_profile, State::kCooldown };

    ResetTimers();
  }

 public:
  void Update() {
    std::uint32_t current_time = _time_provider();
    
    UpdateIfStateExpired(current_time);
    
    const auto& profile = GetSamplingProfile();
    if (current_time - _last_sample_time >= profile.sampling_interval_ms) {
      TakeSample(current_time);
    }
    
    if (current_time - _last_packet_send_time >= profile.packet_send_interval_ms()) {
      SendCurrentPackage();
    }
  }

  void SetStateListener(StateListener state_listener) {
    _state_listener = std::move(state_listener);
  }

  void SetPackageCallback(PackageCallback package_callback) {
    _package_callback = std::move(package_callback);
  }

  void ResetTimers() {
    std::uint32_t current_time = _time_provider();
    
    _last_sample_time = current_time;
    _last_packet_send_time = current_time;
    _last_signal_change_time = current_time;
    _last_state_change_time = current_time;
  }

 public:
  State GetCurrentState() const {
    return _current_state;
  }

  const SamplingProfile& GetSamplingProfile() const {
    return _state_machine[_current_state].current_profile;
  }

  std::uint32_t GetLastSignalChangeTime() const {
    return _last_signal_change_time;
  }

 public:
  void SendCurrentPackage() {
    if (!_package_callback || _current_package.samples_count == 0)
      return;

    _current_package.last_sample_end_ms = _last_sample_time;

    _package_callback(_current_package);

    _last_packet_send_time = _time_provider();
    _current_package.samples_count = 0;
  }

  void SetState(State new_state) {
    if (_current_state != new_state) {
      _last_state_change_time = _time_provider();
      
      SendCurrentPackage();
      _current_state = new_state;
    }
  }

 private:
  void UpdateIfStateExpired(std::uint32_t current_time) {
    const auto& profile = GetSamplingProfile();

    if (profile.max_idle_time_ms == 0)
      return;

    if (current_time - _last_state_change_time > profile.max_idle_time_ms)
      SetState(
        _state_machine[_current_state].next_state
      );
  }

 private:
  void TakeSample(std::uint32_t current_time) {
    _last_sample_time = current_time;

    std::uint8_t sample_value = _state_listener();

    if (_current_package.samples_count == 0) {
      _current_package.timestamp_ms = current_time;
      _current_package.sample_interval_ms = GetSamplingProfile().sampling_interval_ms;
    }

    if (_current_package.samples_count < _current_package.samples.size()) {
      _current_package.samples[_current_package.samples_count++] = sample_value;
    }
    else {
      SendCurrentPackage();
      _current_package.timestamp_ms = current_time;
      _current_package.samples_count = 1;
      _current_package.samples[0] = sample_value;

      return;
    }

    if (_current_package.samples_count >= GetSamplingProfile().packet_samples_count) {
      SendCurrentPackage();
    }
  }

 private:
  std::uint32_t _last_sample_time = 0;
  std::uint32_t _last_packet_send_time = 0;
  std::uint32_t _last_signal_change_time = 0;
  std::uint32_t _last_state_change_time = 0;

  std::array<StateNode, 3> _state_machine;
  State _current_state = State::kIdle;

  Package _current_package = {};

  StateListener _state_listener;
  PackageCallback _package_callback;
  TimeProvider _time_provider;
};