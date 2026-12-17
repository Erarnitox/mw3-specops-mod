# All places where the game calls our code.
#
#   HOOK <address>, <original instruction>, <function in hooks.cpp>, "<what it is for>"
#
# The function runs BEFORE the original instruction. A hook works at any instruction: all registers are saved
# and restored. The only exception is ctr, which changes if the function returns jump_to().
#
# How it works: the patcher replaces the instruction at <address> with a branch to the code below, and moves the
# original instruction into the gap at its end (see patcher/instructions.hpp).

    .machine ppc64
    .text

    .set STACK_IN_USE, 288              # functions may use this much below their stack pointer
    .set REGISTERS, 96                  # struct Registers on our stack
    .set R, REGISTERS
    .set F, REGISTERS + 256
    .set LR, REGISTERS + 512
    .set CTR, REGISTERS + 520
    .set CR, REGISTERS + 528
    .set XER, REGISTERS + 536
    .set FRAME, REGISTERS + 544 + STACK_IN_USE

    .macro HOOK address, original, function, reason
    .text
.Lhook_\@:
    stdu    1, -FRAME(1)
    std     0, R(1)
    mflr    0
    std     0, LR(1)
    bl      save_registers
    bl      \function
    nop
    cmpldi  3, 0
    beq     .Lcontinue_\@
    b       jump
.Lcontinue_\@:
    bl      restore_registers
    ld      0, LR(1)
    mtlr    0
    ld      0, R(1)
    addi    1, 1, FRAME
.Loriginal_\@:
    .space  16                          # the patcher puts the original instruction here

    .pushsection .patches, "a", @progbits   # struct Patch in patch.hpp
.Lpatch_\@:
    .long   \address, \original, 1, .Lhook_\@, .Loriginal_\@
    .asciz  "\reason"
    .space  64 - (. - .Lpatch_\@)
    .popsection
    .endm

#        address   original    function                what it is for
    HOOK 0x13FC58, 0x82BF010C, on_damage,              "god mode, sentries can't be destroyed"
    HOOK 0x12FF14, 0x3C600000, on_player_think,        "L3 + R3: god mode, kill"
    HOOK 0x239A40, 0x83DF0014, on_script_loaded,       "sentry limit, credits"
    HOOK 0x22E20,  0x4BFFF0F9, on_draw_below_hud,      "enemy overlay"
    HOOK 0x22EFC,  0x63E30000, on_draw_above_hud,      "status panel, menu"
    HOOK 0x85748,  0x482D8159, on_frame_end,           "watermark"
    HOOK 0x7D4D8,  0x4BFFDBC9, on_input,               "enemy list, aimbot"
    HOOK 0x7D8F4,  0xF821FF71, on_button,              "menu buttons"
    HOOK 0x2BADA4, 0xF821FF71, on_take_ammo,           "unlimited ammo"
    HOOK 0x2B0C20, 0x2C030000, on_check_fire_perk,     "rapid fire: time between shots"
    HOOK 0x2B0C40, 0xFC011000, on_fire_delay,          "rapid fire: time between shots"
    HOOK 0x2B746C, 0x28040004, on_count_shot,          "rapid fire: full auto"
    HOOK 0x2B0D2C, 0x2C030002, on_check_burst,         "rapid fire: no pause after a burst"
    HOOK 0x2BEFFC, 0x546305AC, on_recoil,              "no recoil"

# ---- shared by all hooks ---------------------------------------------------------------------------------------
    .text

save_registers:                         # also prepares the call of the C++ function
    .irp    n, 2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31
    std     \n, R + 8 * \n(1)
    .endr
    .irp    n, 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31
    stfd    \n, F + 8 * \n(1)
    .endr
    addi    3, 1, FRAME                 # r1 of the game, only for reading
    std     3, R + 8(1)
    mfctr   3
    std     3, CTR(1)
    mfcr    3
    std     3, CR(1)
    mfxer   3
    std     3, XER(1)
    lis     2, .TOC.@ha                 # our own table
    addi    2, 2, .TOC.@l
    addi    3, 1, REGISTERS
    blr

restore_registers:                      # all except r0, r1 and lr
    ld      3, CTR(1)
    mtctr   3
    ld      3, CR(1)
    mtcr    3
    ld      3, XER(1)
    mtxer   3
    .irp    n, 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31
    lfd     \n, F + 8 * \n(1)
    .endr
    .irp    n, 2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31
    ld      \n, R + 8 * \n(1)
    .endr
    blr

jump:                                   # r3 = address
    std     3, CTR(1)
    bl      restore_registers
    ld      0, LR(1)
    mtlr    0
    ld      0, R(1)
    addi    1, 1, FRAME
    bctr

    .section .note.GNU-stack, "", @progbits
