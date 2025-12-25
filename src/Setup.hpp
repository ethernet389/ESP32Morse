#pragma once

#include <array>
#include <memory>
#include <vector>
#include <cstring>
#include <cstdint>

#include <WiFi.h>
#include <Wire.h>
#include <esp_wifi.h>
#include <Arduino.h>
#include <U8g2lib.h>
#include <esp_now.h>

#include "Sampling/ThreeStateAdaptiveSampler.hpp"
#include "Sampling/SampleReceiver.hpp"

#include "DeviceHandlers/RotaryEncoderHandler.hpp"
#include "DeviceHandlers/ButtonHandler.hpp"

#include "MorseDecoding/MorseSampleDecoder.hpp"
#include "MorseDecoding/MorseConverter.hpp" 

#include "DeviceOutputs/BuzzerOutput.hpp"

#include "Network/ESPNowManager.hpp"

#include "Screens/MacAddressesScreen.hpp"
#include "Screens/MorseDisplayScreen.hpp"

#include "TimeProvider.hpp"
#include "Config.hpp"


// Declarations
TimeProvider gTimeProvider = [] {
  return millis();
};

ThreeStateAdaptiveSampler gSampler(
  config::kIdleSamplingProfile,
  config::kCooldownSamplingProfile,
  config::kActiveSamplingProfile,
  gTimeProvider
);

SampleReceiver gSampleReceiver(
  config::kTimeLimit,
  gTimeProvider
);

MorseSampleDecoder gMorseSampleDecoder(
  config::kMorseSampleDecoderTimings,
  gTimeProvider
);

MorseConverter gMorseConverter(
  kEngMorse
);

ButtonHandler gButtonHandler(
  config::kDebounceButtonDelay,
  gTimeProvider
);

RotaryEncoderHandler gEncoderHandler(
  config::kRotaryEncoderDelay,
  RotaryEncoderHandler::PinState::kHigh,
  gTimeProvider
);

ButtonHandler gEncoderButtonHandler(
  config::kDebounceButtonDelay,
  gTimeProvider
);

BuzzerOutput gBuzzerOutput(
  config::Pins::kBuzzerIO
);


ESPNowManager& gESPNowManager = ESPNowManager::GetInstance();

ESPNowManager::MacAddress gMyMacAddress;
ESPNowManager::MacAddress gPartnerMacAddress;

void CallbackOnDataReceive(
  const std::uint8_t* receiver_info,
  const std::uint8_t* bytes, 
  int size
) {
  Package pkg;
  std::memcpy(reinterpret_cast<std::uint8_t*>(&pkg), bytes, size);
}

bool gIsConnected = false;
std::string gMorseSequencePrevious = "";
std::string gMorseSequenceCurrent = "";

U8G2_SSD1306_128X32_UNIVISION_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);

MacAddressesScreen gMacAddressesScreen(u8g2);
MorseDisplayScreen gMorseDisplayScreen(u8g2);

static constexpr std::uint8_t kScreenCount = 2;
std::uint8_t gScreenIdx = 0;


// Configuration
void SetupPins() {
  pinMode(config::Pins::kButton, INPUT_PULLUP);

  Wire.begin(config::Pins::kI2CSDA, config::Pins::kI2CSCK);  

  pinMode(config::Pins::kEncoderCLK, INPUT_PULLUP);
  pinMode(config::Pins::kEncoderDT, INPUT_PULLUP);
  pinMode(config::Pins::kEncoderSW, INPUT_PULLUP);
  pinMode(config::Pins::kBuzzerIO, OUTPUT);
}

void SetupDisplay() {
  u8g2.begin();
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawStr(0, 10, "Booting up...");
  u8g2.sendBuffer();
}

void SetupESPNOW() {
  gESPNowManager.Initialize();

  gMyMacAddress = gESPNowManager.GetSelfMacAddress();
  gPartnerMacAddress = config::TEST_GetReceiverMacAddress(gMyMacAddress);

  gESPNowManager.AddPeer(gPartnerMacAddress);

  gESPNowManager.SetReceiveCallback(
    [] (const ESPNowManager::MacAddress& sender_mac, const std::uint8_t* data, int size) {
      Package pkg;
      std::memcpy(&pkg, data, size);
      
      gSampleReceiver.ReceivePackage(pkg);
      gMorseSampleDecoder.ReceivePackage(pkg);
  });
}

void SetupSampler() {
  gSampler.SetPackageCallback([](const Package& pkg) {
    gESPNowManager.SendData(gPartnerMacAddress, pkg);
  });

  gSampler.SetStateListener([] {
    return digitalRead(config::Pins::kButton) == LOW;
  });
}

void SetupSampleReceiver() {
  gSampleReceiver.SetTimeLimitExceededCallback([] {
    gMorseDisplayScreen.SetConnectionStatus(false);
    gBuzzerOutput.Stop();
  });

  gSampleReceiver.SetSampleCallback([](std::uint8_t sample, std::uint32_t duration) {
    gMorseDisplayScreen.SetConnectionStatus(true);
    gBuzzerOutput.Play(sample ? 1000 : 0);
  });
}

void SetupMorseDecoder() {
  gMorseSampleDecoder.SetSignalCallback([](bool symbol) {
    gMorseSequenceCurrent += symbol ? "-" : "."; 
  });

  gMorseSampleDecoder.SetPauseCallback([] {
    gMorseSequencePrevious = gMorseSequenceCurrent;
    gMorseSequenceCurrent = std::string();

    gMorseDisplayScreen.SetMorseSequence(gMorseSequencePrevious);

    gMorseDisplayScreen.SetDecodedSymbol(
      gMorseConverter.Convert(gMorseSequencePrevious)
    );
  });
}

void SetupButtons() {
  gButtonHandler.SetButtonStateListener([] {
    return digitalRead(config::Pins::kButton) == LOW
      ? ButtonHandler::State::kPressed
      : ButtonHandler::State::kReleased;
  });

  gButtonHandler.SetCallbackOnButtonStateChanged([](ButtonHandler::State new_state) {
    if (new_state == ButtonHandler::State::kPressed) {
      gSampler.SetState(ThreeStateAdaptiveSampler::State::kActive);
    }
    else {
      gSampler.SetState(ThreeStateAdaptiveSampler::State::kCooldown);
    }
  });

  gEncoderButtonHandler.SetCallbackOnButtonStateChanged([](ButtonHandler::State new_state) {
    if (new_state == ButtonHandler::State::kPressed) {
      gMorseDisplayScreen.SetDecodedSymbol('?');
      gMorseDisplayScreen.SetMorseSequence("");

      gMorseSequencePrevious = "";
      gMorseSequenceCurrent = "";
    }
  });
}

void SetupEncoder() {
  gEncoderHandler.SetDTPinListener([] {
    return digitalRead(config::Pins::kEncoderDT) == LOW
      ? RotaryEncoderHandler::PinState::kLow
      : RotaryEncoderHandler::PinState::kHigh;
  });

  gEncoderHandler.SetCLKPinListener([] {
    return digitalRead(config::Pins::kEncoderCLK) == LOW
      ? RotaryEncoderHandler::PinState::kLow
      : RotaryEncoderHandler::PinState::kHigh;
  });

  gEncoderHandler.SetRotationCallback([] (RotaryEncoderHandler::Rotation direction) {
    switch (direction) {
      case RotaryEncoderHandler::Rotation::kClockwise:
        gScreenIdx = (gScreenIdx + kScreenCount + 1) % kScreenCount;
        break;
        
      case RotaryEncoderHandler::Rotation::kCounterClockwise:
        gScreenIdx = (gScreenIdx + kScreenCount - 1) % kScreenCount;
        break;

      default:
        break;
    }
  });
}

void SetupScreens() {
  gMacAddressesScreen.SetMyMacAddress(gMyMacAddress);
  gMacAddressesScreen.SetPartnerMacAddress(gPartnerMacAddress);
}