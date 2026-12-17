#include "patched_game.hpp"

#include "instructions.hpp"

#include <algorithm>
#include <format>
#include <fstream>
#include <stdexcept>

namespace {

constexpr std::uint64_t page_size = 0x10000;

constexpr std::uint64_t round_up_to_page(std::uint64_t value) {
    return (value + page_size - 1) / page_size * page_size;
}

} // namespace

std::vector<PatchRequest> read_patches(const ElfFile& mod) {
    constexpr std::size_t record_size = 64;
    constexpr std::size_t reason_offset = 20;
    std::vector<PatchRequest> patches;
    for (auto rest = mod.section(".patches"); rest.size() >= record_size; rest = rest.subspan(record_size)) {
        const auto field = [&](std::size_t index) {
            return static_cast<std::uint32_t>(big_endian(rest.subspan(index * 4, 4)));
        };
        const auto reason = rest.subspan(reason_offset, record_size - reason_offset);
        patches.push_back({field(0), field(1), field(2) == 1, field(3), field(4),
                           std::string{reason.begin(), std::ranges::find(reason, 0)}});
    }
    return patches;
}

void PatchedGame::make_room() {
    const auto segments = file_.segments();
    if (segments.size() < 2 || !segments[0].is_loaded() || !segments[1].is_loaded())
        throw std::runtime_error{"the game has unexpected segments"};
    const auto& code = segments[0];
    const auto& data = segments[1];

    const std::uint64_t code_size = data.offset - code.offset; // up to the start of the data in the file
    const std::uint64_t data_size = round_up_to_page(data.address + data.memory_size) - data.address;
    change(ElfFile::file_size_field(0), to_big_endian(code_size, 8), "code segment: include the added code (file)");
    change(ElfFile::memory_size_field(0), to_big_endian(code_size, 8), "code segment: include the added code (memory)");
    change(ElfFile::memory_size_field(1), to_big_endian(data_size, 8), "data segment: room for our variables");
}

void PatchedGame::add_code(const ElfFile& mod) {
    for (const auto& segment : mod.segments()) {
        if (!segment.is_loaded() || segment.file_size == 0) continue; // variables aren't in the file
        const auto code = mod.bytes(segment.offset, segment.file_size);
        const std::uint64_t offset = offset_of(static_cast<std::uint32_t>(segment.address), code.size());
        if (!std::ranges::all_of(file_.bytes(offset, code.size()), [](auto byte) { return byte == 0; }))
            throw std::runtime_error{"the place for the added code is not empty"};
        change(offset, {code.begin(), code.end()}, "added code");
    }
}

void PatchedGame::apply(const PatchRequest& patch) {
    const std::uint64_t offset = offset_of(patch.address, 4);
    const auto found = static_cast<std::uint32_t>(big_endian(file_.bytes(offset, 4)));
    if (found != patch.original)
        throw std::runtime_error{std::format("{:#x} ({}): expected {:08x}, but the game has {:08x}", patch.address,
                                             patch.reason, patch.original, found)};
    if (!patch.is_hook) {
        change(offset, to_big_endian(patch.value, 4), patch.reason);
        return;
    }
    std::vector<std::uint8_t> original;
    for (const auto instruction : ppc::moved(patch.original, patch.address, patch.original_slot))
        std::ranges::copy(to_big_endian(instruction, 4), std::back_inserter(original));
    const std::uint64_t slot = offset_of(patch.original_slot, original.size());
    change(slot, std::move(original), patch.reason + " (original instruction)");
    change(offset, to_big_endian(ppc::branch(patch.address, patch.value), 4), patch.reason + " (hook)");
}

std::uint64_t PatchedGame::offset_of(std::uint32_t address, std::uint64_t size) const {
    for (const auto& segment : file_.segments())
        if (segment.is_loaded() && address >= segment.address && address + size <= segment.address + segment.file_size)
            return address - segment.address + segment.offset;
    throw std::runtime_error{std::format("{:#x} is not in the file", address)};
}

void PatchedGame::change(std::uint64_t offset, std::vector<std::uint8_t> bytes, std::string reason) {
    file_.write(offset, bytes);
    changes_.push_back({offset, std::move(bytes), std::move(reason)});
}

void PatchedGame::save_radare2_script(const std::filesystem::path& path) const {
    constexpr std::size_t bytes_per_line = 256;
    std::ofstream script{path};
    script << "# MW3 BLES01431 1.24 default.elf, full Spec Ops mod. Apply to the clean file:\n"
              "#   r2 -n -w -q -i full.r2 default.elf\n"
              "# -n = raw file, so addresses are FILE OFFSETS (virtual address - 0x10000).\n";
    for (const auto& [offset, bytes, reason] : changes_) {
        script << std::format("# {}\n", reason);
        for (std::size_t line = 0; line < bytes.size(); line += bytes_per_line) {
            script << "wx ";
            for (std::size_t i = line; i < std::min(line + bytes_per_line, bytes.size()); ++i)
                script << std::format("{:02x}", bytes[i]);
            script << std::format(" @ {:#x}\n", offset + line);
        }
    }
    script.close();
    if (!script) throw std::runtime_error{"can't write " + path.string()};
}
