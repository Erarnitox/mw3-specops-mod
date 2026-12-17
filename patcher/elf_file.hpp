// Reads and changes a 64-bit big endian ELF file.
#pragma once

#include <cstdint>
#include <filesystem>
#include <span>
#include <string_view>
#include <vector>

class ElfFile {
public:
    struct Segment {
        std::uint32_t type;
        std::uint64_t offset; // in the file
        std::uint64_t address;
        std::uint64_t file_size;
        std::uint64_t memory_size;

        bool is_loaded() const { return type == 1; }
    };

    explicit ElfFile(const std::filesystem::path& path);
    void save(const std::filesystem::path& path) const;

    std::vector<Segment> segments() const;
    std::span<const std::uint8_t> section(std::string_view name) const;

    std::span<const std::uint8_t> bytes(std::uint64_t offset, std::uint64_t size) const;
    void write(std::uint64_t offset, std::span<const std::uint8_t> bytes);

    // Offsets of the two sizes of a segment, to change them.
    static std::uint64_t file_size_field(std::size_t segment);
    static std::uint64_t memory_size_field(std::size_t segment);

private:
    std::uint64_t number(std::uint64_t offset, int size) const;

    std::vector<std::uint8_t> data_;
};

std::uint64_t big_endian(std::span<const std::uint8_t> bytes);
std::vector<std::uint8_t> to_big_endian(std::uint64_t value, int size);
