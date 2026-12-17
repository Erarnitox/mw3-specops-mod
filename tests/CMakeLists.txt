# Checks for parts that also work on a PC
add_executable(unit_tests unit_tests.cpp)
target_include_directories(unit_tests PRIVATE "${PROJECT_SOURCE_DIR}/src")
add_test(NAME unit COMMAND unit_tests)

# Checks that run the patched code of the game in an emulator
find_program(QEMU_PPC64 qemu-ppc64)
if(TARGET patched_game AND QEMU_PPC64)
    foreach(name gameplay hooks overlay weapons visibility health_bars)
        add_test(NAME ${name} COMMAND "${CMAKE_CURRENT_SOURCE_DIR}/run.sh" ${name})
        set_tests_properties(${name} PROPERTIES
            ENVIRONMENT "PATCHED_ELF=${PATCHED_ELF};GAME_ELF=${GAME_ELF}")
    endforeach()
else()
    message(STATUS "Only the unit tests are available: the others need the game and qemu-ppc64")
endif()
