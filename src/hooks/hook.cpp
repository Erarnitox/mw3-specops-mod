//----------------------------------------
// File:      hook.cpp
// Author:    erarnitox - David Partsch
// Email:     david@erarnitox.de
// Website:   https://erarnitox.de
// Copyright: (c) 2026 David Partsch
// License:   MIT
// Date:      2026-12-17
// Revision:  6f8fec1
//----------------------------------------

#include "hooks/hook.hpp"

//----------------------------------------
// Saves everything except r0, r1 and lr, and prepares the call of the handler: its parameter in r3, our own table
// in r2
//----------------------------------------
[[gnu::naked]] void save_registers() {
  asm(R"(
      .irp    n, 2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31
      std     \n, %[r] + 8 * \n(1)
      .endr
      .irp    n, 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31
      stfd    \n, %[f] + 8 * \n(1)
      .endr
      addi    3, 1, %[size]
      std     3, %[r] + 8(1)
      mfctr   3
      std     3, %[ctr](1)
      mfcr    3
      std     3, %[cr](1)
      mfxer   3
      std     3, %[xer](1)
      lis     2, .TOC.@ha
      addi    2, 2, .TOC.@l
      addi    3, 1, %[registers]
      blr
  )"
      :
      : [registers] "i"(hook_stack::registers), [size] "i"(hook_stack::size), [r] "i"(hook_stack::r),
        [f] "i"(hook_stack::f), [ctr] "i"(hook_stack::ctr), [cr] "i"(hook_stack::cr), [xer] "i"(hook_stack::xer));
}

//----------------------------------------
// The opposite, again without r0, r1 and lr
//----------------------------------------
[[gnu::naked]] void restore_registers() {
  asm(R"(
      ld      3, %[ctr](1)
      mtctr   3
      ld      3, %[cr](1)
      mtcr    3
      ld      3, %[xer](1)
      mtxer   3
      .irp    n, 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31
      lfd     \n, %[f] + 8 * \n(1)
      .endr
      .irp    n, 2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31
      ld      \n, %[r] + 8 * \n(1)
      .endr
      blr
  )"
      :
      : [r] "i"(hook_stack::r), [f] "i"(hook_stack::f), [ctr] "i"(hook_stack::ctr), [cr] "i"(hook_stack::cr),
        [xer] "i"(hook_stack::xer));
}

//----------------------------------------
// Leaves the hook without the original instruction. The handler returned the address in r3.
//----------------------------------------
[[gnu::naked]] void jump_to_result() {
  asm(R"(
      std     3, %[ctr](1)
      bl      %[restore_registers]
      ld      0, %[lr](1)
      mtlr    0
      ld      0, %[r](1)
      addi    1, 1, %[size]
      bctr
  )"
      :
      : [restore_registers] "i"(restore_registers), [size] "i"(hook_stack::size), [r] "i"(hook_stack::r),
        [lr] "i"(hook_stack::lr), [ctr] "i"(hook_stack::ctr));
}
