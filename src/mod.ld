/* Where our code and variables are in the memory of the game.
 *
 * code: the game's file has zeros between the end of its code and the start of its data (0x6A0000).
 * ram:  after the game's variables, up to the end of their last 64 KB page.
 */
MEMORY {
    code (rx)  : ORIGIN = 0x692B00,  LENGTH = 0x6A0000 - 0x692B00
    ram  (rw)  : ORIGIN = 0x25AC320, LENGTH = 0x25B0000 - 0x25AC320
}

PHDRS {
    code PT_LOAD;
    ram PT_LOAD;
}

SECTIONS {
    .text   : { *(.text .text.*) } > code : code
    .rodata : { *(.rodata .rodata.* .data.rel.ro .data.rel.ro.*) } > code : code
    .got    : { *(.got .toc) } > code : code

    .turret_pool ORIGIN(ram) + LENGTH(ram) - SIZEOF(.turret_pool) (NOLOAD) : { *(.bss.turret_pool) } > ram : ram
    .bss ORIGIN(ram) (NOLOAD) : { *(.bss .bss.* COMMON) } > ram : ram

    .not_allowed : { *(.data .data.* .sdata .sdata.* .init_array .init_array.* .ctors .tbss .tdata) } > code : code
    .patches 0 (INFO) : { KEEP(*(.patches)) }
    /DISCARD/ : { *(.comment .note* .eh_frame* .gnu*) }
}

ASSERT(SIZEOF(.not_allowed) == 0, "a variable has a start value, or a constructor has to run before the game")
ASSERT(ADDR(.bss) + SIZEOF(.bss) <= ADDR(.turret_pool), "too many variables")
