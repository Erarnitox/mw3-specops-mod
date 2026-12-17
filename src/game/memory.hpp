// Access to the memory of the game. The game uses 32-bit addresses, our code 64-bit pointers.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace game {

enum class Address : std::uint32_t {};

constexpr Address operator+(Address address, std::uint32_t offset) {
    return Address{static_cast<std::uint32_t>(address) + offset};
}

// The object of type T that the game keeps at this address.
template <typename T>
T& at(Address address) {
    return *reinterpret_cast<T*>(static_cast<std::uintptr_t>(address));
}

// Element `index` of an array that the game keeps at this address.
template <typename T>
T& at(Address array, int index) {
    return (&at<T>(array))[index];
}

// A pointer as the game stores it: 4 bytes. It is "true" when it can point to something.
template <typename T>
class Pointer {
public:
    explicit operator bool() const { return value_ >= 0x10000 && value_ < 0x40000000 && value_ % 4 == 0; }
    T* get() const { return reinterpret_cast<T*>(static_cast<std::uintptr_t>(value_)); }
    T* operator->() const { return get(); }
    T& operator*() const { return *get(); }

private:
    std::uint32_t value_;
};

// Bytes of a structure whose meaning we don't know or don't need.
template <std::size_t Size>
using Unknown = std::array<std::byte, Size>;

} // namespace game
