#include "Setup.hpp"


void setup() {
  Serial.begin(115200);

  SetupPins();
  SetupDisplay();
  SetupESPNOW();
  SetupSampler();
  SetupSampleReceiver();
  SetupMorseDecoder();
  SetupButtons();
  SetupEncoder();
  SetupScreens();
}

void loop() {  
  gSampler.Update();
  gButtonHandler.Update();
  gEncoderHandler.Update();
  gSampleReceiver.Update();
  gMorseSampleDecoder.Update();

  if (gScreenIdx == 0) {
    gMacAddressesScreen.Draw();
  }
  else {
    gMorseDisplayScreen.NeedsRedraw();
    gMorseDisplayScreen.Draw();
  }

  delay(1);
}