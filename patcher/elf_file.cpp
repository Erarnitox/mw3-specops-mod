//----------------------------------------
// File:      elf_file.cpp
// Author:    erarnitox - David Partsch
// Email:     david@erarnitox.de
// Website:   https://erarnitox.de
// Copyright: (c) 2026 David Partsch
// License:   MIT
// Date:      2026-12-17
// Revision:  6f8fec1
//----------------------------------------

#include "elf_file.hpp"

#include <algorithm>
#include <array>
#include <format>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>

//----------------------------------------
// The list of segments follows directly after the ELF header
//----------------------------------------
static constexpr std::uint64_t program_headers = 0x40;
static constexpr std::uint64_t program_header_size = 0x38;

//----------------------------------------
// Adds one byte after the other at the lower end
//----------------------------------------
std::uint64_t big_endian(std::span<const std::uint8_t> bytes) {
  std::uint64_t value = 0;
  for (const std::uint8_t byte : bytes) value = value << 8 | byte;
  return value;
}

//----------------------------------------
// Starts with the highest byte
//----------------------------------------
std::vector<std::uint8_t> to_big_endian(std::uint64_t value, int size) {
  std::vector<std::uint8_t> bytes;
  for (int i = size - 1; i >= 0; --i) bytes.push_back(static_cast<std::uint8_t>(value >> (8 * i)));
  return bytes;
}

//----------------------------------------
// The first bytes say: ELF, 64 bit, big endian
//----------------------------------------
ElfFile::ElfFile(const std::filesystem::path& path) {
  std::ifstream file{path, std::ios::binary};
  if (not file) throw std::runtime_error{"can't open " + path.string()};
  data_.assign(std::istreambuf_iterator<char>{file}, {});

  constexpr std::array<std::uint8_t, 6> ppc64_magic{0x7F, 'E', 'L', 'F', 2, 2};
  if (data_.size() < 0x40 || not std::ranges::equal(bytes(0, 6), ppc64_magic) || number(0x20, 8) != program_headers)
    throw std::runtime_error{path.string() + " is not a 64-bit big endian ELF file"};
}

//----------------------------------------
// Closing the file shows whether everything was written
//----------------------------------------
void ElfFile::save(const std::filesystem::path& path) const {
  std::ofstream file{path, std::ios::binary};
  file.write(reinterpret_cast<const char*>(data_.data()), static_cast<std::streamsize>(data_.size()));
  file.close();
  if (not file) throw std::runtime_error{"can't write " + path.string()};
}

//----------------------------------------
// Reads the list of segments
//----------------------------------------
std::vector<ElfFile::Segment> ElfFile::segments() const {
  std::vector<Segment> result;
  for (std::uint64_t i = 0; i < number(0x38, 2); ++i) {
    const std::uint64_t header = program_headers + i * program_header_size;
    result.push_back({static_cast<std::uint32_t>(number(header, 4)), number(header + 0x08, 8), number(header + 0x10, 8),
                      number(header + 0x20, 8), number(header + 0x28, 8)});
  }
  return result;
}

//----------------------------------------
// The names of the sections are in a section of their own
//----------------------------------------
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

//----------------------------------------
// Part of the ELF header
//----------------------------------------
std::uint64_t ElfFile::entry_point() const {
  return number(0x18, 8);
}

//----------------------------------------
// Looks for the segment that contains the address
//----------------------------------------
std::uint64_t ElfFile::offset_of(std::uint64_t address, std::uint64_t size) const {
  for (const Segment& segment : segments())
    if (segment.is_loaded() && address >= segment.address && address + size <= segment.address + segment.file_size)
      return address - segment.address + segment.offset;
  throw std::runtime_error{std::format("{:#x} is not in the file", address)};
}

//----------------------------------------
// All other functions read the file with this one, so nothing is read outside of it
//----------------------------------------
std::span<const std::uint8_t> ElfFile::bytes(std::uint64_t offset, std::uint64_t size) const {
  if (offset > data_.size() || size > data_.size() - offset) throw std::out_of_range{"outside of the ELF file"};
  return std::span{data_}.subspan(offset, size);
}

//----------------------------------------
// bytes() checks the range
//----------------------------------------
void ElfFile::write(std::uint64_t offset, std::span<const std::uint8_t> new_bytes) {
  (void)bytes(offset, new_bytes.size());
  std::ranges::copy(new_bytes, data_.begin() + static_cast<std::ptrdiff_t>(offset));
}

//----------------------------------------
// Fifth member of the segment's header
//----------------------------------------
std::uint64_t ElfFile::file_size_field(std::size_t segment) {
  return program_headers + segment * program_header_size + 0x20;
}

//----------------------------------------
// The member after it
//----------------------------------------
std::uint64_t ElfFile::memory_size_field(std::size_t segment) {
  return file_size_field(segment) + 8;
}

//----------------------------------------
// All numbers in the file are big endian
//----------------------------------------
std::uint64_t ElfFile::number(std::uint64_t offset, int size) const {
  return big_endian(bytes(offset, static_cast<std::uint64_t>(size)));
}
