/*----------------------------------------
 * File:      mod.ld
 * Author:    erarnitox - David Partsch
 * Email:     david@erarnitox.de
 * Website:   https://erarnitox.de
 * Copyright: (c) 2026 David Partsch
 * License:   MIT
 * Date:      2026-12-17
 * Revision:  6f8fec1
 *----------------------------------------
 */

/* Where our code and variables are in the memory of the game.
 *
 * The patcher writes memory.ld while the mod is built. It contains the free space of your game file:
 *   code: the file has zeros between the end of the game's code and the start of its data.
 *   ram:  after the game's variables, up to the end of their last 64 KB page.
 */
INCLUDE memory.ld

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
