#pragma once

#include <utility>
#include <functional>

#include "../TimeProvider.hpp"


class ButtonHandler {
 public:
  enum State {
    kPressed  = 0,
    kReleased = 1,
  };

 public:
  using CallbackOnButtonStateChanged = std::function<void(State)>;
  using ButtonStateListener          = std::function<State()>;

 public:
  ButtonHandler(const std::uint32_t debounce_delay, TimeProvider time_provider)
    : _debounce_delay(debounce_delay)
    , _time_provider(std::move(time_provider))
  {
    _last_debounce_time = _time_provider();
  }

  void Update() {
    if (!_button_state_listener)
      return;

    std::uint32_t current_time = _time_provider();

    State raw_state = _button_state_listener();
    bool state_changed = (raw_state != _last_raw_state);

    if (state_changed) {
      _last_raw_state = raw_state;
      _last_debounce_time = current_time;
    }

    if (current_time - _last_debounce_time < _debounce_delay) {
      return;
    }

    if (raw_state == _last_stable_state)
      return;

    _last_stable_state = raw_state;

    if (_callback_on_state_changed)
      _callback_on_state_changed(_last_stable_state);
  }

 public:
  void SetButtonStateListener(ButtonStateListener button_state_listener) {
    _button_state_listener = std::move(button_state_listener);

    if (_button_state_listener) {
      _last_stable_state = _button_state_listener();
      _last_raw_state = _last_stable_state;
    }
  }

  void SetCallbackOnButtonStateChanged(CallbackOnButtonStateChanged callback_on_state_changed) {
    _callback_on_state_changed = std::move(callback_on_state_changed);
  }

 private:
  std::uint32_t _debounce_delay;
  std::uint32_t _last_debounce_time = 0;

  TimeProvider _time_provider;

  State _last_stable_state = State::kReleased;
  State _last_raw_state    = State::kReleased;

  ButtonStateListener _button_state_listener = nullptr;

  CallbackOnButtonStateChanged _callback_on_state_changed = nullptr;
};