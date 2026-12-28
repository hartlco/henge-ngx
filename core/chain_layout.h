#ifndef HENGEVM_CHAIN_LAYOUT_H
#define HENGEVM_CHAIN_LAYOUT_H

/* The emitter can branch to any of the fixed-size entries in hv_chain_thunk. */
#define HV_CHAIN_ENTRIES 16
#define HV_CHAIN_ENTRY_SHIFT 5

/* Offsets needed by both the translator and the shared memory path in enter.S.
   cpu.h checks them against the C structures. */
#define HV_CPU_HELPER_INFO 0x5a0
#define HV_CPU_HELPER_JOIN 0x5b0
#define HV_CPU_TLB         0x600

#endif
