# ESP32Morse - Simple Morse trasmitter using ESP-NOW

## Prerequisites
- ESP32 plate with WiFi (tested on ESP32S)
- Button
- Passive Buzzer (but you can use active, if override code)
- SSD1306 128x32 display
- Encoder (encoder's button isn't necessary)

## Default Wiring Layout
![Default scheme](assets/scheme.png)

You can define different layout in `Config.hpp`

## Features
- Using ESP-NOW for communication

- Configurable debounce delays for buttons and encoder

- Configurable three state sampling (`Idle`, `Cooldown`, `Active`)
  - `Idle`: When button is pressed
  - `Cooldown`: When button is released recently
  - `Idle`: When button is released for a long time

- Connectivity status
  - If your transmitter is paired with other transmitter, 
    it shows on display `Connected`. Otherwise - `Disconnected`
  - Also there is implemented protection for accidental disconnection.

- Screen navigation via encoder
  - There are only two screens on nowadays, so it's not really impressing

- Configurable Morse decoder
  - It translates samples ("continuos" signal) into characters depending on
    pause and signal durations


## Work cycle of three state sampling
![Work cycle of sampling](assets/sampling_simulation.jpg)

## TODO
- More screens (settings, recipient chooser)
- Adaptive decoder (decoding speed should depend on operators speed)
- Decoder flush button, which clears queue of signals
- Use C instead of C++ (not neccesary)
- Override this shit-code

## Possible implementation
![Main view](assets/impl//main_view.jpg)
![Addresses](assets/impl/addresses.jpg)
![Connected](assets/impl/connected.jpg)
![Disconnected](assets/impl/disconnected.jpg)
![Unknown Symbol](assets/impl/unknown_symbol.jpg)