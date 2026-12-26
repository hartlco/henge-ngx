#include "harness.h"

    .arch armv8.4-a
    .text
    .p2align 14
    .globl _loops_begin, _loops_finish
_loops_begin:

// The destination and the counter normally live in the HvCpu. A grouped
// store can miss, including on the very first pass through this block.
PROGRAM loop_rgb
1:  ldrb w16, [x0, x7]
    ldrb w17, [x0, x3]
    ldrb w4, [x0]
    strb w16, [x6]
    strb w17, [x6, #1]
    strb w4, [x6, #2]
    add x0, x0, #4
    add x6, x6, #3
    subs w15, w15, #1
    b.ne 1b
    eor x9, x6, x7
    add x10, x15, x9
END loop_rgb

PROGRAM loop_pair
1:  ldp w6, w7, [x0], #8
    stp w7, w6, [x1], #8
    sub w15, w15, #1
    cbnz w15, 1b
END loop_pair

PROGRAM loop_byte
1:  ldrb w6, [x0], #1
    strb w6, [x1], #1
    subs x2, x2, #1
    b.ne 1b
END loop_byte

PROGRAM loop_word
1:  ldr x15, [x0], #8
    str x15, [x1], #8
    subs x2, x2, #8
    b.hs 1b
END loop_word

// These two accesses can form a group. Its address needs host x6.
PROGRAM loop_same_base
1:  ldrb w6, [x0], #1
    strb w6, [x0], #1
    subs x2, x2, #1
    b.ne 1b
END loop_same_base

// Borrow x0, including across both refill and helper returns.
PROGRAM loop_refill
1:  ldrb w15, [x1]
    add x9, x10, x11
    add x12, x13, x14
    strb w15, [x1, #1]
    add x1, x1, #2
    subs x2, x2, #1
    b.ne 1b
END loop_refill

PROGRAM loop_lane
1:  ldrh w6, [x0]
    ld1 {v6.h}[1], [x0], x7
    str q6, [x1], #16
    subs w15, w15, #1
    b.ne 1b
END loop_lane

PROGRAM loop_math
1:  adc x6, x6, x7
    madd x7, x6, x3, x7
    bfi x6, x7, #17, #6
    movk x7, #15, lsl #32
    subs w15, w15, #1
    b.ne 1b
END loop_math

// The first available register is x0. CB(N)Z must read the loop value
// when an interrupt arrives, even if the original guest x0 is nonzero.
PROGRAM loop_borrow
1:  add x9, x10, x11
    add x12, x13, x14
    sub w15, w15, #1
    cbnz w15, 1b
END loop_borrow

PROGRAM loop_zero
1:  sub w15, w15, #1
    add x7, x7, x15
    cbz w15, 1b
END loop_zero

PROGRAM loop_fault
1:  ldrb w7, [x0], #1
    strb w7, [x6]
    .globl _loops_store
_loops_store:
    strb w7, [x6, #1]
    add x6, x6, #2
    subs w15, w15, #1
    b.ne 1b
END loop_fault

PROGRAM loop_control
1:  add x4, x4, x5
    subs x2, x2, #1
    b.ne 1b
END loop_control

PROGRAM loop_barrier
1:  add x6, x6, x7
    dmb ish
    subs x2, x2, #1
    b.ne 1b
END loop_barrier

PROGRAM loop_atomic
1:  ldar w6, [x0]
    add w7, w6, w7
    subs x2, x2, #1
    b.ne 1b
END loop_atomic

PROGRAM loop_platform
1:  add x6, x6, x28
    subs x2, x2, #1
    b.ne 1b
END loop_platform

PROGRAM loop_pressure
1:  madd x0, x1, x2, x3
    madd x4, x5, x6, x7
    madd x8, x9, x10, x11
    madd x12, x13, x14, x15
    madd x16, x17, x19, x20
    madd x21, x22, x23, x24
    madd x25, x26, x27, x29
    subs x30, x30, #1
    b.ne 1b
END loop_pressure

    .p2align 14
_loops_finish:
