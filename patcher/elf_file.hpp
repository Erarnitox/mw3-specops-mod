//----------------------------------------
// File:      elf_file.hpp
// Author:    erarnitox - David Partsch
// Email:     david@erarnitox.de
// Website:   https://erarnitox.de
// Copyright: (c) 2026 David Partsch
// License:   MIT
// Date:      2026-12-17
// Revision:  6f8fec1
//----------------------------------------

#pragma once

#include <cstdint>
#include <filesystem>
#include <span>
#include <string_view>
#include <vector>

//----------------------------------------
// Reads and changes a 64-bit big endian ELF file
//----------------------------------------
class ElfFile {
public:
  //----------------------------------------
  // A part of the file that is loaded into memory
  //----------------------------------------
  struct Segment {
    std::uint32_t type;
    std::uint64_t offset; // in the file
    std::uint64_t address;
    std::uint64_t file_size;
    std::uint64_t memory_size;

    //----------------------------------------
    // Other segments only contain information
    //----------------------------------------
    bool is_loaded() const {
      return type == 1;
    }
  };

  //----------------------------------------
  // Reads the file. Throws if it has another format.
  //----------------------------------------
  explicit ElfFile(const std::filesystem::path& path);

  //----------------------------------------
  // Writes the file with all changes
  //----------------------------------------
  void save(const std::filesystem::path& path) const;

  //----------------------------------------
  // All segments, also those that aren't loaded
  //----------------------------------------
  std::vector<Segment> segments() const;

  //----------------------------------------
  // Content of a section, for example ".patches"
  //----------------------------------------
  std::span<const std::uint8_t> section(std::string_view name) const;

  //----------------------------------------
  // Address of the first function, or of its descriptor in a file for the PS3
  //----------------------------------------
  std::uint64_t entry_point() const;

  //----------------------------------------
  // Where an address is in the file. Throws if it isn't there.
  //----------------------------------------
  std::uint64_t offset_of(std::uint64_t address, std::uint64_t size) const;

  //----------------------------------------
  // A part of the file. Throws if it is outside.
  //----------------------------------------
  std::span<const std::uint8_t> bytes(std::uint64_t offset, std::uint64_t size) const;

  //----------------------------------------
  // Changes a part of the file. Its size stays the same.
  //----------------------------------------
  void write(std::uint64_t offset, std::span<const std::uint8_t> bytes);

  //----------------------------------------
  // Where the header stores how much of a segment is in the file
  //----------------------------------------
  static std::uint64_t file_size_field(std::size_t segment);

  //----------------------------------------
  // Where the header stores how much memory a segment gets
  //----------------------------------------
  static std::uint64_t memory_size_field(std::size_t segment);

private:
  //----------------------------------------
  // Reads a number of the header
  //----------------------------------------
  std::uint64_t number(std::uint64_t offset, int size) const;

  std::vector<std::uint8_t> data_;
};

//----------------------------------------
// The PS3 stores the highest byte of a number first
//----------------------------------------
std::uint64_t big_endian(std::span<const std::uint8_t> bytes);

//----------------------------------------
// The opposite: a number as `size` bytes
//----------------------------------------
std::vector<std::uint8_t> to_big_endian(std::uint64_t value, int size);
