//----------------------------------------
// File:      text.hpp
// Author:    erarnitox - David Partsch
// Email:     david@erarnitox.de
// Website:   https://erarnitox.de
// Copyright: (c) 2026 David Partsch
// License:   MIT
// Date:      2026-12-17
// Revision:  6f8fec1
//----------------------------------------

#pragma once

#include <array>
#include <cstddef>

//----------------------------------------
// Builds short texts without memory allocation: Text{} << "Enemies " << 7
//----------------------------------------
class Text {
public:
  //----------------------------------------
  // Adds a text
  //----------------------------------------
  constexpr Text& operator<<(const char* text) {
    while (*text) append(*text++);
    return *this;
  }

  //----------------------------------------
  // Adds a number
  //----------------------------------------
  constexpr Text& operator<<(int number) {
    std::array<char, 10> digits{};
    std::size_t count = 0;
    unsigned rest = number < 0 ? 
      0U - static_cast<unsigned>(number) 
      : static_cast<unsigned>(number);

    do {
      digits[count++] = static_cast<char>('0' + rest % 10);
      rest /= 10;
    } while (rest);

    if (number < 0) append('-');
    while (count) append(digits[--count]);
    return *this;
  }

  //----------------------------------------
  // For functions of the game
  //----------------------------------------
  constexpr const char* c_str() const {
    return characters_.data();
  }

private:
  //----------------------------------------
  // Cuts off what is too long
  //----------------------------------------
  constexpr void append(char c) {
    if (length_ + 1 < characters_.size()) characters_[length_++] = c;
  }

  std::array<char, 32> characters_{};
  std::size_t length_ = 0;
};
