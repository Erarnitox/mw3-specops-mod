#----------------------------------------
# File:      Game.cmake
# Author:    erarnitox - David Partsch
# Email:     david@erarnitox.de
# Website:   https://erarnitox.de
# Copyright: (c) 2026 David Partsch
# License:   MIT
# Date:      2026-12-17
# Revision:  6f8fec1
#----------------------------------------

# check_game(<default.elf> <offsets.hpp>): is this the version of the game that offsets.hpp describes?
# Another version stops the build, except with -D AT_YOUR_OWN_RISK=ON.
function(check_game game_elf offsets)
  if(NOT EXISTS "${game_elf}")
    message(FATAL_ERROR "${game_elf} is missing. Get it from your PS3: ./mod.sh fetch <ps3-ip>, then ./mod.sh decrypt")
  endif()
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${game_elf}" "${offsets}")

  file(STRINGS "${offsets}" expected REGEX "elf_sha256 =")
  string(REGEX REPLACE ".*\"(.*)\".*" "\\1" expected "${expected}")
  file(SHA256 "${game_elf}" found)
  if(found STREQUAL expected)
    return()
  endif()

  set(problem "${game_elf} is not the game that src/game/offsets.hpp describes: another version, or already changed.")
  if(AT_YOUR_OWN_RISK)
    message(WARNING "${problem} Going ahead at your own risk.")
  else()
    message(FATAL_ERROR "${problem}
See \"Adjust for other versions\" in docs/development.md, or go ahead at your own risk:
  ./mod.sh build --at-your-own-risk     or     cmake --preset default -D AT_YOUR_OWN_RISK=ON")
  endif()
endfunction()
