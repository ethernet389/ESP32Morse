#pragma once

#include <string>
#include <cstdint>

#include <U8g2lib.h>


class MorseDisplayScreen {
 public:
  explicit MorseDisplayScreen(U8G2& u8g2) 
    : _u8g2(&u8g2) 
  {}

  void SetDecodedSymbol(char symbol) {
    _decoded_symbol = symbol;
    _needs_redraw = true;
  }

  void SetMorseSequence(const std::string& sequence) {
    _morse_sequence = sequence;
    _needs_redraw = true;
  }

  void SetConnectionStatus(bool is_connected) {
    if (_is_connected == is_connected)
      return;

    _is_connected = is_connected;
    _needs_redraw = true;
  }

  void Draw() {
    if (!_needs_redraw) {
      return;
    }

    _u8g2->clearBuffer();
    
    char symbol_str[2] = {_decoded_symbol, '\0'};
    
    int16_t symbol_width = _u8g2->getStrWidth(symbol_str);
    int16_t x_center = (128 - symbol_width) / 2;
    _u8g2->drawStr(x_center, 10, symbol_str);
    
    int16_t sequence_width = _u8g2->getStrWidth(_morse_sequence.c_str());
    x_center = (128 - sequence_width) / 2;
    _u8g2->drawStr(x_center, 20, _morse_sequence.c_str());
    
    std::string status_text = _is_connected ? "Connected" : "Disconnected";
    
    int16_t status_width = _u8g2->getStrWidth(status_text.c_str());
    x_center = (128 - status_width) / 2;
    _u8g2->drawStr(x_center, 30, status_text.c_str());
    
    _u8g2->sendBuffer();
    
    _needs_redraw = false;
  }

  void NeedsRedraw() {
    _needs_redraw = true;
  }

 private:
  U8G2* _u8g2;
  
  char _decoded_symbol = '?';
  std::string _morse_sequence = "";
  bool _is_connected = false;
  
  bool _needs_redraw = true;
};