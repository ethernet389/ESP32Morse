#pragma once

#include <cstdint>
#include <functional>

#include "../TimeProvider.hpp"


class RotaryEncoderHandler {
 public:
  enum Rotation {
    kNone             =  0,
    kClockwise        =  1,
    kCounterClockwise = -1,
  };

  enum PinState {
    kLow  = 0,
    kHigh = 1,
  };

 public:
  using RotationCallback = std::function<void(Rotation)>;
  using PinListener      = std::function<PinState()>;

 public:
  RotaryEncoderHandler(
    std::uint32_t rotary_delay,
    PinState pin_state_in_quiet,
    TimeProvider time_provider
  )
    : _time_provider(std::move(time_provider))
    , _rotary_delay(rotary_delay)
    , _pin_state_in_quiet(pin_state_in_quiet)
    , _last_dt_state(pin_state_in_quiet)
    , _last_clk_state(pin_state_in_quiet)
  {
    _last_rotation_time = _time_provider();
  }

 public:
  void Update() {
    if (!_rotation_callback)
      return;

    std::uint32_t current_time = _time_provider();

    if (current_time - _last_rotation_time < _rotary_delay)
      return;

    PinState current_dt_state  = _dt_pin_listener();
    PinState current_clk_state = _clk_pin_listener();

    if (current_clk_state != _last_clk_state) {
      Rotation direction = Rotation::kNone;

      bool is_rising_edge = (_last_clk_state == PinState::kLow && 
                           current_clk_state == PinState::kHigh);

      bool is_falling_edge = (_last_clk_state == PinState::kHigh && 
                            current_clk_state == PinState::kLow);

      if ((_pin_state_in_quiet == PinState::kHigh && is_falling_edge) ||
        (_pin_state_in_quiet == PinState::kLow && is_rising_edge)) {

        bool dt_matches_quiet = (current_dt_state == _pin_state_in_quiet);
        
        direction = dt_matches_quiet 
          ? Rotation::kClockwise 
          : Rotation::kCounterClockwise;
      }

      if (direction != Rotation::kNone) {
        _last_rotation_time = current_time;

        if (_rotation_callback)
          _rotation_callback(direction);
      }

      _last_clk_state = current_clk_state;
    }

    _last_dt_state = current_dt_state;
  }

 public: 
  void SetDTPinListener(PinListener dt_pin_listener) {
    _dt_pin_listener = std::move(dt_pin_listener);

    if (_dt_pin_listener) {
      _last_dt_state = _dt_pin_listener();
    }
  }

  void SetCLKPinListener(PinListener clk_pin_listener) {
    _clk_pin_listener = std::move(clk_pin_listener);
    
    if (_clk_pin_listener) {
      _last_clk_state = _clk_pin_listener();
    }
  } 

  void SetRotationCallback(RotationCallback rotation_callback) {
    _rotation_callback = std::move(rotation_callback); 
  }

 private:
  TimeProvider _time_provider;

  std::uint32_t _rotary_delay;

  PinState _pin_state_in_quiet;
  PinState _last_dt_state;
  PinState _last_clk_state;

  std::uint32_t _last_rotation_time = 0;

  PinListener _dt_pin_listener = nullptr;
  PinListener _clk_pin_listener = nullptr;

  RotationCallback _rotation_callback = nullptr;
};