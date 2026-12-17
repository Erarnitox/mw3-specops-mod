//----------------------------------------
// File:      signature.cpp
// Author:    erarnitox - David Partsch
// Email:     david@erarnitox.de
// Website:   https://erarnitox.de
// Copyright: (c) 2026 David Partsch
// License:   MIT
// Date:      2026-12-17
// Revision:  6f8fec1
//----------------------------------------

#include "signature.hpp"

#include "elf_file.hpp"
#include "instructions.hpp"

#include <algorithm>
#include <format>
#include <ranges>
#include <stdexcept>
#include <string>

//----------------------------------------
// The value of a hexadecimal digit
//----------------------------------------
static std::uint32_t digit(char character) {
  constexpr std::string_view digits = "0123456789ABCDEF";
  const std::size_t value = digits.find(character);
  if (value == std::string_view::npos)
    throw std::invalid_argument{std::format("'{}' doesn't belong in a signature", character)};
  return static_cast<std::uint32_t>(value);
}

//----------------------------------------
// The instructions are separated by spaces
//----------------------------------------
Signature::Signature(std::string_view text) {
  for (const auto part : std::views::split(text, ' ')) {
    std::string_view word{part.begin(), part.end()};
    if (word.starts_with('>')) {
      place_ = words_.size();
      word.remove_prefix(1);
    }
    add(word);
  }
  if (upper_half_.has_value() != lower_half_.has_value())
    throw std::invalid_argument{"a signature needs both halves of an address: HHHH and LLLL"};
}

//----------------------------------------
// Digits that can be different don't get into the mask
//----------------------------------------
void Signature::add(std::string_view word) {
  if (word.size() != 8) throw std::invalid_argument{std::format("'{}' in a signature doesn't have 8 digits", word)};

  std::string digits{word};
  if (word.ends_with("HHHH")) upper_half_ = words_.size();
  if (word.ends_with("LLLL")) lower_half_ = words_.size();
  if (word.ends_with("HHHH") || word.ends_with("LLLL")) digits.replace(4, 4, "????");

  Word result{0, 0};
  for (const char character : digits) {
    const bool any = character == '?';
    result.value = result.value << 4 | (any ? 0 : digit(character));
    result.mask = result.mask << 4 | (any ? 0x0 : 0xF);
  }
  words_.push_back(result);
}

//----------------------------------------
// Compares the signature with every position. Code that uses the same variable twice counts only once.
//----------------------------------------
std::vector<std::uint32_t> Signature::find_in(std::span<const std::uint8_t> code, std::uint32_t code_address) const {
  const std::size_t size = words_.size() * 4;
  std::vector<std::uint32_t> result;

  for (std::size_t start = 0; start + size <= code.size(); start += 4) {
    const auto instruction = [&](std::size_t index) {
      return static_cast<std::uint32_t>(big_endian(code.subspan(start + index * 4, 4)));
    };
    const auto matches = [&](std::size_t index) {
      return (instruction(index) & words_[index].mask) == words_[index].value;
    };
    if (not std::ranges::all_of(std::views::iota(std::size_t{0}, words_.size()), matches)) continue;

    const std::uint32_t found =
      upper_half_ ? ppc::join_halves(instruction(*upper_half_) & 0xFFFFU, instruction(*lower_half_) & 0xFFFFU)
                  : code_address + static_cast<std::uint32_t>(start + place_ * 4);
    if (not std::ranges::contains(result, found)) result.push_back(found);
  }
  return result;
}
