// The game's file while we change it. Remembers every change for the radare2 script.
#pragma once

#include "elf_file.hpp"

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

struct PatchRequest { // struct Patch from src/hooks/patch.hpp, as the patcher reads it
    std::uint32_t address;
    std::uint32_t original;
    bool is_hook;
    std::uint32_t value;
    std::uint32_t original_slot;
    std::string reason;
};

std::vector<PatchRequest> read_patches(const ElfFile& mod);

class PatchedGame {
public:
    explicit PatchedGame(const std::filesystem::path& path) : file_{path} {}

    // Makes the two segments of the game larger, so that they include the code and the variables of the mod.
    void make_room();
    void add_code(const ElfFile& mod);
    void apply(const PatchRequest& patch);

    void save(const std::filesystem::path& path) const { file_.save(path); }
    void save_radare2_script(const std::filesystem::path& path) const;

private:
    struct Change {
        std::uint64_t offset;
        std::vector<std::uint8_t> bytes;
        std::string reason;
    };

    std::uint64_t offset_of(std::uint32_t address, std::uint64_t size) const;
    void change(std::uint64_t offset, std::vector<std::uint8_t> bytes, std::string reason);

    ElfFile file_;
    std::vector<Change> changes_;
};
