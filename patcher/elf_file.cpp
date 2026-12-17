#include "elf_file.hpp"

#include <algorithm>
#include <array>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>

namespace {

constexpr std::uint64_t program_headers = 0x40; // directly after the ELF header
constexpr std::uint64_t program_header_size = 0x38;

} // namespace

std::uint64_t big_endian(std::span<const std::uint8_t> bytes) {
    std::uint64_t value = 0;
    for (const std::uint8_t byte : bytes) value = value << 8 | byte;
    return value;
}

std::vector<std::uint8_t> to_big_endian(std::uint64_t value, int size) {
    std::vector<std::uint8_t> bytes;
    for (int i = size - 1; i >= 0; --i) bytes.push_back(static_cast<std::uint8_t>(value >> (8 * i)));
    return bytes;
}

ElfFile::ElfFile(const std::filesystem::path& path) {
    std::ifstream file{path, std::ios::binary};
    if (!file) throw std::runtime_error{"can't open " + path.string()};
    data_.assign(std::istreambuf_iterator<char>{file}, {});

    constexpr std::array<std::uint8_t, 6> ppc64_magic{0x7F, 'E', 'L', 'F', 2, 2};
    if (data_.size() < 0x40 || !std::ranges::equal(bytes(0, 6), ppc64_magic) || number(0x20, 8) != program_headers)
        throw std::runtime_error{path.string() + " is not a 64-bit big endian ELF file"};
}

void ElfFile::save(const std::filesystem::path& path) const {
    std::ofstream file{path, std::ios::binary};
    file.write(reinterpret_cast<const char*>(data_.data()), static_cast<std::streamsize>(data_.size()));
    file.close();
    if (!file) throw std::runtime_error{"can't write " + path.string()};
}

std::vector<ElfFile::Segment> ElfFile::segments() const {
    std::vector<Segment> result;
    for (std::uint64_t i = 0; i < number(0x38, 2); ++i) {
        const std::uint64_t header = program_headers + i * program_header_size;
        result.push_back({static_cast<std::uint32_t>(number(header, 4)), number(header + 0x08, 8),
                          number(header + 0x10, 8), number(header + 0x20, 8), number(header + 0x28, 8)});
    }
    return result;
}

std::span<const std::uint8_t> ElfFile::section(std::string_view name) const {
    const std::uint64_t headers = number(0x28, 8);
    const auto header_of = [&](std::uint64_t index) { return headers + index * 0x40; };
    const auto content_of = [&](std::uint64_t header) {
        return bytes(number(header + 0x18, 8), number(header + 0x20, 8));
    };
    const auto names = content_of(header_of(number(0x3E, 2)));
    for (std::uint64_t i = 0; i < number(0x3C, 2); ++i) {
        const std::uint64_t header = header_of(i);
        if (name == reinterpret_cast<const char*>(names.subspan(number(header, 4)).data())) return content_of(header);
    }
    throw std::runtime_error{"no section " + std::string{name}};
}

std::span<const std::uint8_t> ElfFile::bytes(std::uint64_t offset, std::uint64_t size) const {
    if (offset > data_.size() || size > data_.size() - offset) throw std::out_of_range{"outside of the ELF file"};
    return std::span{data_}.subspan(offset, size);
}

void ElfFile::write(std::uint64_t offset, std::span<const std::uint8_t> new_bytes) {
    (void)bytes(offset, new_bytes.size()); // checks the range
    std::ranges::copy(new_bytes, data_.begin() + static_cast<std::ptrdiff_t>(offset));
}

std::uint64_t ElfFile::file_size_field(std::size_t segment) {
    return program_headers + segment * program_header_size + 0x20;
}
std::uint64_t ElfFile::memory_size_field(std::size_t segment) { return file_size_field(segment) + 8; }

std::uint64_t ElfFile::number(std::uint64_t offset, int size) const {
    return big_endian(bytes(offset, static_cast<std::uint64_t>(size)));
}
