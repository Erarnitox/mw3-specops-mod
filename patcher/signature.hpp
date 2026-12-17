//----------------------------------------
// File:      signature.hpp
// Author:    erarnitox - David Partsch
// Email:     david@erarnitox.de
// Website:   https://erarnitox.de
// Copyright: (c) 2026 David Partsch
// License:   MIT
// Date:      2026-12-17
// Revision:  6f8fec1
//----------------------------------------

#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

//----------------------------------------
// Finds a piece of code again, even if it moved. src/game/offsets.hpp explains how signatures are written
//----------------------------------------
class Signature {
public:
  //----------------------------------------
  // Reads the text. Throws if it is not a signature.
  //----------------------------------------
  explicit Signature(std::string_view text);

  //----------------------------------------
  // Every address that the signature stands for. There should be exactly one.
  //----------------------------------------
  std::vector<std::uint32_t> find_in(std::span<const std::uint8_t> code, std::uint32_t code_address) const;

private:
  //----------------------------------------
  // One instruction. Only the bits in the mask have to be the same.
  //----------------------------------------
  struct Word {
    std::uint32_t value;
    std::uint32_t mask;
  };

  //----------------------------------------
  // Adds an instruction that is written as 8 characters
  //----------------------------------------
  void add(std::string_view word);

  std::vector<Word> words_;
  std::size_t place_ = 0;                 // the word with the >
  std::optional<std::size_t> upper_half_; // the words with HHHH and LLLL
  std::optional<std::size_t> lower_half_;
};
