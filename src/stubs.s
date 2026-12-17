# Adapters between the game (ELFv1 calls, its own r2) and overlay.c (clang, ELFv2 calls).
    .machine ppc64
    .text
    .set GAME_TOC, 0x6AE2C8
    .macro SETTOC
    lis     2, .TOC.@ha
    addi    2, 2, .TOC.@l
    .endm

# --- C code calling the game -------------------------------------------------
# Arguments 9 and 10 move from 96/104(r1) (ELFv2) to 0x70/0x78(r1) (ELFv1).
    .macro THUNK name, addr, fix
    .globl \name
    .type \name, @function
\name:
    mflr    0
    std     0, 16(1)
    ld      11, 96(1)
    ld      12, 104(1)
    stdu    1, -0x100(1)
    std     2, 0xe0(1)
    std     11, 0x70(1)
    std     12, 0x78(1)
    lis     2, GAME_TOC@ha
    addi    2, 2, GAME_TOC@l
    bl      \addr
    \fix    3, 3
    ld      2, 0xe0(1)
    addi    1, 1, 0x100
    ld      0, 16(1)
    mtlr    0
    blr
    .endm
    .macro zext d, s
    clrldi  \d, \s, 32
    .endm
    THUNK g_DrawRect,     x_DrawRect,     extsw
    THUNK g_DrawQuad,     x_DrawQuad,     extsw
    THUNK g_DrawText,     x_DrawText,     extsw
    THUNK g_TextWidth,    x_TextWidth,    extsw
    THUNK g_ScrPlace,     x_ScrPlace,     zext
    THUNK g_ClientDObj,   x_ClientDObj,   zext
    THUNK g_TagPos,       x_TagPos,       extsw
    THUNK g_Milliseconds, x_Milliseconds, extsw

# --- the game calling C code -------------------------------------------------
    .macro ENTER
    mflr    0
    std     0, 16(1)
    stdu    1, -0x100(1)
    std     2, 0xe0(1)
    std     3, 0xc0(1)
    std     4, 0xc8(1)
    std     5, 0xd0(1)
    .endm
    .macro ARGS
    ld      3, 0xc0(1)
    ld      4, 0xc8(1)
    ld      5, 0xd0(1)
    .endm
    .macro LEAVE
    addi    1, 1, 0x100
    ld      0, 16(1)
    mtlr    0
    .endm
    .macro HOOK_BEFORE name, cfunc, orig        # C function first, then the replaced call
    .globl \name
\name:
    ENTER
    SETTOC
    extsw   3, 3
    clrldi  4, 4, 32
    bl      \cfunc
    nop
    ld      2, 0xe0(1)
    ARGS
    bl      \orig
    LEAVE
    blr
    .endm
    .macro HOOK_AFTER name, cfunc, orig         # the replaced call first, then the C function
    .globl \name
\name:
    ENTER
    bl      \orig
    std     3, 0xd8(1)
    ld      3, 0xc0(1)
    SETTOC
    extsw   3, 3
    bl      \cfunc
    nop
    ld      2, 0xe0(1)
    ld      3, 0xd8(1)
    LEAVE
    blr
    .endm
    HOOK_BEFORE h_esp,   ov_esp,   x_DrawNames
    HOOK_AFTER  h_hud,   ov_hud,   x_DrawHudElems
    HOOK_BEFORE h_frame, ov_frame, x_FrameEnd
    HOOK_BEFORE h_input, ov_input, x_FinishMove

    .globl h_key                                # replaces the first instruction of 0x7D8F4
h_key:
    ENTER
    SETTOC
    extsw   3, 3
    extsw   4, 4
    bl      ov_key
    nop
    cmpwi   3, 0
    ld      2, 0xe0(1)
    ARGS
    LEAVE
    bnelr                                       # used by the menu
    stdu    1, -0x90(1)                         # original instruction
    b       x_KeyBindingNext

# --- weapon settings --------------------------------------------------------
# Each hook replaces one instruction with a plain b, so the link register stays untouched.
# Only registers that the game overwrites before it reads them again are used.
    .macro SETTING reg, opt                     # cr0 = setting compared with 0
    lis     \reg, \opt@ha
    lbz     \reg, \opt@l(\reg)
    cmpwi   \reg, 0
    .endm

    .globl h_ammo                               # 0x2BADA4, start of "take ammo out of the clip"
h_ammo:
    SETTING 11, opt_ammo
    bnelr                                       # unlimited: return before it does anything
    stdu    1, -0x90(1)                         # original instruction
    b       x_TakeAmmo

    .globl h_rapid                              # 0x2B0C24, beq (r3 = rapid fire perk)
h_rapid:
    SETTING 4, opt_rapid
    beq     1f
    lis     3, 0x2b09fc@ha                      # as if the player had the perk, but the delay
    addi    3, 3, 0x2b09fc@l                    # is divided by a 0.3 from elsewhere in the file
    lfs     2, 0(3)
    lfs     1, -0x2c44(3)
    b       x_RapidDivide
1:  cmpwi   3, 0                                # original check
    bne     2f
    b       x_RapidSkip
2:  b       x_RapidPerk

    .globl h_auto                               # 0x2B7468, addic r4,r4,1 (shots since the trigger was pulled)
h_auto:
    SETTING 5, opt_rapid
    addic   4, 4, 1
    beq     1f
    li      4, 0                                # always the first shot: full auto
1:  b       x_AutoNext

    .globl h_burst                              # 0x2B0D30, blt (r3 = burst length)
h_burst:
    SETTING 4, opt_rapid
    bne     1f                                  # no pause after a burst
    cmpwi   3, 2                                # original check
    blt     1f
    b       x_BurstPause
1:  b       x_BurstSkip

    .globl h_recoil                             # 0x2BEFC4, beq (r4 = perk that reduces recoil)
h_recoil:
    SETTING 5, opt_recoil
    beq     1f
    fsubs   30, 30, 30                          # recoil is multiplied by 0
    b       x_RecoilNext
1:  cmpwi   4, 0                                # original check
    bne     2f
    b       x_RecoilNext
2:  b       x_RecoilPerk
