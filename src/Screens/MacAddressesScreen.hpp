#pragma once

#include <array>
#include <string>
#include <cstdint>
#include <cstring>

#include <U8g2lib.h>


class MacAddressesScreen {
 public:
  explicit MacAddressesScreen(U8G2& u8g2) 
    : _u8g2(&u8g2) 
  {}

  void SetMyMacAddress(const std::array<uint8_t, 6>& mac) {
    _my_mac = mac;
    _my_mac_string = FormatMacAddress(mac);
  }

  void SetPartnerMacAddress(const std::array<uint8_t, 6>& mac) {
    _partner_mac = mac;
    _partner_mac_string = FormatMacAddress(mac);
  }

  void Draw() {
    _u8g2->clearBuffer();
    _u8g2->setFont(u8g2_font_6x10_tf);
  
    _u8g2->drawStr(0, 10, "MAC Addresses");
    _u8g2->drawHLine(0, 12, 128);
    _u8g2->setFont(u8g2_font_5x8_tf);
    _u8g2->drawStr(0, 22, "My:");
    _u8g2->drawStr(20, 22, _my_mac_string.c_str());
    _u8g2->drawStr(0, 32, "To:");
    _u8g2->drawStr(20, 32, _partner_mac_string.c_str());
  
    _u8g2->sendBuffer();
  }

 private:
  std::string FormatMacAddress(const std::array<uint8_t, 6>& mac) {
    char buffer[18];
    std::snprintf(buffer, sizeof(buffer), 
             "%02X:%02X:%02X:%02X:%02X:%02X",
             mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    return std::string(buffer);
  }

 private:
  U8G2* _u8g2;
  
  std::array<uint8_t, 6> _my_mac = {0};
  std::array<uint8_t, 6> _partner_mac = {0};
  
  std::string _my_mac_string;
  std::string _partner_mac_string;
};