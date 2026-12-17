# Functions of the game that C++ code can call. They are declared in functions.hpp.
#
#   GAME_FUNCTION <name in C++>, <address in the game>
#
# The game uses an older calling convention than clang (ELFv1 instead of ELFv2). Two things differ:
# r2 has to point to the game's own table, and arguments 9 to 14 are in another place on the stack.

    .machine ppc64
    .text

    .set GAME_TOC, 0x6AE2C8
    .set FRAME, 0xC0
    .set SAVED_R2, 0xA8
    .set OUR_ARGUMENT_9, 96         # from the stack pointer, ELFv2
    .set GAME_ARGUMENT_9, 112       # from the stack pointer, ELFv1

    .macro GAME_FUNCTION name, address, result=extsw
    .globl  \name
    .type   \name, @function
\name:
    mflr    0
    std     0, 16(1)
    stdu    1, -FRAME(1)
    std     2, SAVED_R2(1)
    .irp    slot, 0, 8, 16, 24, 32, 40
    ld      11, FRAME + OUR_ARGUMENT_9 + \slot(1)
    std     11, GAME_ARGUMENT_9 + \slot(1)
    .endr
    lis     2, GAME_TOC@ha
    addi    2, 2, GAME_TOC@l
    lis     12, \address@ha
    addi    12, 12, \address@l
    mtctr   12
    bctrl
    \result 3, 3                    # the game returns 32 bits, clang expects 64
    ld      2, SAVED_R2(1)
    addi    1, 1, FRAME
    ld      0, 16(1)
    mtlr    0
    blr
    .size   \name, . - \name
    .endm

    .macro pointer to, from
    clrldi  \to, \from, 32
    .endm

    GAME_FUNCTION game_draw_rect,       0x35B7F8
    GAME_FUNCTION game_draw_quad,       0x35CB0C
    GAME_FUNCTION game_draw_text,       0x35C0C0
    GAME_FUNCTION game_text_width,      0x349318
    GAME_FUNCTION game_viewport,        0x96BB4, pointer
    GAME_FUNCTION game_skeleton,        0x212938, pointer
    GAME_FUNCTION game_bone_position,   0x2A688
    GAME_FUNCTION game_milliseconds,    0x1E339C
    GAME_FUNCTION game_send_command,    0x2D94C8
    GAME_FUNCTION game_damage,          0x13F9B0

    .section .note.GNU-stack, "", @progbits
