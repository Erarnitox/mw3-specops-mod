//----------------------------------------
// File:      memory.hpp
// Author:    erarnitox - David Partsch
// Email:     david@erarnitox.de
// Website:   https://erarnitox.de
// Copyright: (c) 2026 David Partsch
// License:   MIT
// Date:      2026-12-17
// Revision:  6f8fec1
//----------------------------------------

#pragma once

#include "game/offsets.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

//----------------------------------------
// Access to the memory of the game
//----------------------------------------
namespace game {
  //----------------------------------------
  // The game uses 32-bit addresses, our code has 64-bit pointers
  //----------------------------------------
  enum class Address : std::uint32_t {};

  //----------------------------------------
  // Compares two names while compiling
  //----------------------------------------
  consteval bool is_same_text(const char* a, const char* b) {
    while (*a == *b && *a) ++a, ++b;
    return *a == *b;
  }

  //----------------------------------------
  // Doesn't exist. The compiler shows this name when address_of() gets a wrong one.
  //----------------------------------------
  void this_name_is_not_in_offsets_hpp();

  //----------------------------------------
  // Looks up a name in the tables of offsets.hpp. A wrong name stops the build.
  //----------------------------------------
  consteval Address address_of(const char* name) {
    for (const Place& place : places::functions)
      if (is_same_text(place.name, name)) return Address{place.address};
    for (const Place& place : places::variables)
      if (is_same_text(place.name, name)) return Address{place.address};
    for (const Place& place : places::hooks)
      if (is_same_text(place.name, name)) return Address{place.address};
    for (const Place& place : places::patches)
      if (is_same_text(place.name, name)) return Address{place.address};
    this_name_is_not_in_offsets_hpp();
    return {};
  }

  //----------------------------------------
  // The object of type T that the game keeps at this address
  //----------------------------------------
  template <typename T>
  T& at(Address address) {
    return *reinterpret_cast<T*>(static_cast<std::uintptr_t>(address));
  }

  //----------------------------------------
  // Element `index` of an array that the game keeps at this address
  //----------------------------------------
  template <typename T>
  T& at(Address array, int index) {
    return (&at<T>(array))[index];
  }

  //----------------------------------------
  // A pointer as the game stores it: 4 bytes
  //----------------------------------------
  template <typename T>
  class Pointer {
  public:
    //----------------------------------------
    // True when it can point to something
    //----------------------------------------
    explicit operator bool() const {
      return value_ >= 0x10000 && value_ < 0x40000000 && value_ % 4 == 0;
    }

    //----------------------------------------
    // The same pointer for our code
    //----------------------------------------
    T* get() const {
      return reinterpret_cast<T*>(static_cast<std::uintptr_t>(value_));
    }

    //----------------------------------------
    // Access to a member of the object
    //----------------------------------------
    T* operator->() const {
      return get();
    }

    //----------------------------------------
    // Access to the object
    //----------------------------------------
    T& operator*() const {
      return *get();
    }

  private:
    std::uint32_t value_;
  };

  //----------------------------------------
  // The bytes between two known members of a structure. We don't know what they mean, or don't need them.
  //----------------------------------------
  template <std::size_t Begin, std::size_t End>
    requires(Begin < End)
  using Gap = std::array<std::byte, End - Begin>;
} // namespace game
