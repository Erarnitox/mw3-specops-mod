# MW3 BLES01431 1.24 default.self - code added in the unused tail of the text segment.
# PPC64 big endian.  Built by build.py, which supplies CAVE / VARS.
    .machine ppc64
    .text
start:
    .set G_Damage,        start + (0x13F9B0 - CAVE)
    .set G_Damage_ret,    start + (0x140698 - CAVE)
    .set SendServerCmd,   start + (0x2D94C8 - CAVE)

# ---------------------------------------------------------------- damage filter
# Hooked at 0x13FC58 inside G_Damage (was: lwz r21,0x10c(r31)).
# r31 = entity being hit, r22 = damage.  LR was already saved by G_Damage.
    .globl hook_damage
hook_damage:
    lwz     21, 0x10c(31)           # original instruction: ent->client
    cmpwi   21, 0
    bne     1f
    # --- not a player: is it a turret owned by a player? ---
    lwz     3, 0x11c(31)            # ent->turretInfo
    cmpwi   3, 0
    beqlr
    lhz     4, 0x86(31)             # sentry owner entity number, 0x7ff = none
    cmplwi  4, 0x7ff
    bgelr
    mulli   4, 4, 0x270
    lis     3, 0x10EEAD8@ha         # g_entities
    addi    3, 3, 0x10EEAD8@l
    add     3, 3, 4
    lwz     3, 0x10c(3)             # owner->client
    cmpwi   3, 0
    beqlr
    b       no_damage
1:  # --- a player ---
    lis     3, 0x3fff               # damage used by the script function kill()
    ori     3, 3, 0xffff
    cmpw    22, 3
    beqlr
    lwz     3, 0x104(21)            # client number
    cmplwi  3, 3
    bgt     no_damage
    slwi    3, 3, 4
    lis     4, VARS@ha
    addi    4, 4, VARS@l
    lwzx    3, 4, 3                 # god mode switched off?
    cmpwi   3, 0
    bnelr
no_damage:
    li      3, 0
    b       G_Damage_ret            # leave G_Damage, "no damage done"

# ------------------------------------------------------------- button combo
# Hooked at 0x12FF14 inside ClientThink (was: lis r3,0).
# r31 = player entity, r25 = client, r30 = current usercmd.
# VARS[client]: +0 god mode off, +4 combo start time, +8 last time, +12 stage
    .globl hook_think
hook_think:
    stdu    1, -0xd0(1)
    mflr    0
    std     0, 0xe0(1)
    std     29, 0xc0(1)
    lwz     5, 0x104(25)
    cmplwi  5, 3
    bgt     out
    slwi    5, 5, 4
    lis     29, VARS@ha
    addi    29, 29, VARS@l
    add     29, 29, 5
    lis     6, 0x10E615C@ha
    lwz     6, 0x10E615C@l(6)       # level.time (ms)
    lwz     7, 8(29)
    cmpw    6, 7
    stw     6, 8(29)
    bge     2f
    li      7, 0                    # time ran backwards: new map or restart
    stw     7, 0(29)                # -> god mode back on
    stw     7, 4(29)
    stw     7, 12(29)
2:  lwz     4, 4(30)                # cmd->buttons
    andi.   3, 4, 0x2004            # L3 (hold breath/sprint) and R3 (melee)
    cmpwi   3, 0x2004
    bne     released
    lwz     7, 4(29)
    cmpwi   7, 0
    bne     3f
    stw     6, 4(29)
    b       out
3:  subf    8, 7, 6                 # how long the combo has been held
    lwz     9, 12(29)
    cmpwi   9, 1
    beq     stage1
    bgt     out
    cmpwi   8, 400
    blt     out
    li      9, 1                    # 0.4 s: toggle god mode
    stw     9, 12(29)
    lwz     9, 0(29)
    xori    9, 9, 1
    stw     9, 0(29)
    cmpwi   9, 0
    lis     4, (CAVE + msg_off - start)@ha
    addi    4, 4, (CAVE + msg_off - start)@l
    bne     4f
    lis     4, (CAVE + msg_on - start)@ha
    addi    4, 4, (CAVE + msg_on - start)@l
4:  lwz     3, 0x104(25)
    bl      SendServerCmd
    b       out
stage1:
    cmpwi   8, 3000
    blt     out
    li      9, 2                    # 3 s: kill this player
    stw     9, 12(29)
    lwz     3, 0x150(31)            # health
    cmpwi   3, 0
    ble     out
    li      11, 0
    stw     11, 0(29)               # god mode back on for the next round
    # same preparation as the script function kill() at 0x179918
    li      3, 1
    stb     3, 0x125(31)            # takedamage = 1
    lis     3, 0
    ori     3, 3, 0xaf02
    stbx    11, 25, 3
    lwz     3, 0x13c(31)
    rlwinm  3, 3, 0, 0, 29          # clear god / demi-god flags
    stw     3, 0x13c(31)
    stw     11, 0x70(1)
    std     11, 0x78(1)
    std     11, 0x80(1)
    std     11, 0x88(1)
    std     11, 0x90(1)
    lwz     3, 0xec(31)
    stw     3, 0xa0(1)
    lwz     3, 0xf0(31)
    stw     3, 0xa4(1)
    lwz     3, 0xf4(31)
    stw     3, 0xa8(1)
    mr      3, 31                   # target
    li      4, 0                    # inflictor -> world
    li      5, 0                    # attacker  -> world
    li      6, 0                    # direction
    addi    7, 1, 0xa0              # point
    lis     8, 0x3fff               # damage, passes the filter above
    ori     8, 8, 0xffff
    li      9, 0
    li      10, 0
    bl      G_Damage
    b       out
released:
    li      3, 0
    stw     3, 4(29)
    stw     3, 12(29)
out:
    ld      29, 0xc0(1)
    ld      0, 0xe0(1)
    mtlr    0
    addi    1, 1, 0xd0
    lis     3, 0                    # original instruction
    blr

# ------------------------------------------------------------- script patcher
# Hooked at 0x239A40 in the script loader (was: lwz r30,0x14(r31)).
# r31 = ScriptFile {name, clen, len, bytecodeLen, buffer, bytecode}
    .globl hook_script
hook_script:
    lwz     30, 0x14(31)            # original instruction: bytecode
    lwz     3, 0x0c(31)             # bytecodeLen
    lis     4, (CAVE + table - start)@ha
    addi    4, 4, (CAVE + table - start)@l
5:  lwz     5, 0(4)                 # script length this entry belongs to
    cmpwi   5, 0
    beqlr
    cmpw    5, 3
    bne     6f
    lwz     6, 4(4)                 # offset
    add     6, 6, 30
    lwz     7, 8(4)                 # expected bytes
    lwz     8, 0(6)
    cmpw    7, 8
    bne     6f
    lwz     8, 12(4)                # new bytes
    stw     8, 0(6)
6:  addi    4, 4, 16
    b       5b

    .balign 4
msg_off:
    .asciz  "gmb \"\025God mode ^1OFF^7 - keep holding to die\""
    .balign 4
msg_on:
    .asciz  "gmb \"\025God mode ^2ON\""
    .balign 16
table:
