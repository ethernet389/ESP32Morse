#pragma once

#include <string>
#include <unordered_map>


class MorseConverter {
 public:
  using Alphabet = std::unordered_map<std::string, char>;

 public:
  MorseConverter(MorseConverter::Alphabet alphabet)
    : _alphabet(std::move(alphabet))
  {}

  char Convert(const std::string& morse) const {
    auto it = _alphabet.find(morse);

    if (it == _alphabet.end())
      return '?';

    return it->second;
  }

 private:
  Alphabet _alphabet;
};


static inline MorseConverter::Alphabet kEngMorse = {
  {".-", 'A'},
  {"-...", 'B'},
  {"-.-.", 'C'},
  {"-..", 'D'},
  {".", 'E'},
  {"..-.", 'F'},
  {"--.", 'G'},
  {"....", 'H'},
  {"..", 'I'},
  {".---", 'J'},
  {"-.-", 'K'},
  {".-..", 'L'},
  {"--", 'M'},
  {"-.", 'N'},
  {"---", 'O'},
  {".--.", 'P'},
  {"--.-", 'Q'},
  {".-.", 'R'},
  {"...", 'S'},
  {"-", 'T'},
  {"..-", 'U'},
  {"...-", 'V'},
  {".--", 'W'},
  {"-..-", 'X'},
  {"-.--", 'Y'},
  {"--..", 'Z'},
  {"-----", '0'},
  {".----", '1'},
  {"..---", '2'},
  {"...--", '3'},
  {"....-", '4'},
  {".....", '5'},
  {"-....", '6'},
  {"--...", '7'},
  {"---..", '8'},
  {"----.", '9'},
};