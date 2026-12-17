// Builds short texts without memory allocation: Text{} << "Enemies " << 7
#pragma once

#include <array>
#include <cstddef>

class Text {
public:
    constexpr Text& operator<<(const char* text) {
        while (*text) append(*text++);
        return *this;
    }

    constexpr Text& operator<<(int number) {
        std::array<char, 10> digits{};
        std::size_t count = 0;
        unsigned rest = number < 0 ? 0U - static_cast<unsigned>(number) : static_cast<unsigned>(number);
        do {
            digits[count++] = static_cast<char>('0' + rest % 10);
            rest /= 10;
        } while (rest);
        if (number < 0) append('-');
        while (count) append(digits[--count]);
        return *this;
    }

    constexpr const char* c_str() const { return characters_.data(); }

private:
    constexpr void append(char c) {
        if (length_ + 1 < characters_.size()) characters_[length_++] = c; // too long: cut off
    }

    std::array<char, 32> characters_{};
    std::size_t length_ = 0;
};
