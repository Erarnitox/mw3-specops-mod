#----------------------------------------
# File:      Ps3.cmake
# Author:    erarnitox - David Partsch
# Email:     david@erarnitox.de
# Website:   https://erarnitox.de
# Copyright: (c) 2026 David Partsch
# License:   MIT
# Date:      2026-12-17
# Revision:  6f8fec1
#----------------------------------------

# build_for_ps3(<target> <linker script>): compiles and links a target for the PS3's main processor.
#
# There is no official target for that without the SDK. 64-bit PowerPC Linux is close enough: the machine code is
# the same, and the differences in calling convention are handled in src/game/function.hpp and src/hooks/hook.hpp.

# Only the headers of the C++ standard library, no library to link. Headers that need an operating system don't work.
set(PS3_CXX_HEADERS ${CMAKE_CXX_IMPLICIT_INCLUDE_DIRECTORIES})
list(FILTER PS3_CXX_HEADERS INCLUDE REGEX "c\\+\\+")
list(TRANSFORM PS3_CXX_HEADERS PREPEND "SHELL:-isystem ")

set(PS3_MACHINE --target=powerpc64-unknown-linux-gnu -mabi=elfv2 -mcpu=970 -mno-altivec)

function(build_for_ps3 target linker_script)
  set(cxx_flags
    -O2
    -ffreestanding -nostdinc++      # no operating system
    -fno-exceptions -fno-rtti       # these need a runtime library
    -fno-threadsafe-statics
    -fno-asynchronous-unwind-tables
    -fno-stack-protector
    -fno-pic                        # the addresses are fixed
    -fno-jump-tables
    -fno-builtin                    # don't turn the loop in memcpy into a call of memcpy
    -fno-strict-aliasing            # we look at the game's memory in our own way
    -fno-math-errno -ffp-contract=fast)
  target_compile_options(${target} PRIVATE ${PS3_MACHINE} ${cxx_flags} ${PS3_CXX_HEADERS})

  cmake_path(ABSOLUTE_PATH linker_script)
  target_link_options(${target} PRIVATE ${PS3_MACHINE} -nostdlib -static -fuse-ld=lld
    "LINKER:--script=${linker_script}" LINKER:--no-dynamic-linker LINKER:--build-id=none LINKER:-z,norelro
    LINKER:--entry=0)
  set_target_properties(${target} PROPERTIES SUFFIX .elf LINK_DEPENDS "${linker_script}"
    POSITION_INDEPENDENT_CODE OFF)
endfunction()
