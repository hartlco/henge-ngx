#include "harness.h"
#include "mmu.h"
#include "translate.h"
#include <stdlib.h>

DECLARE_PROGRAM(loop_rgb);
DECLARE_PROGRAM(loop_pair);
DECLARE_PROGRAM(loop_byte);
DECLARE_PROGRAM(loop_word);
DECLARE_PROGRAM(loop_same_base);
DECLARE_PROGRAM(loop_refill);
DECLARE_PROGRAM(loop_zero);
DECLARE_PROGRAM(loop_lane);
DECLARE_PROGRAM(loop_math);
DECLARE_PROGRAM(loop_borrow);
DECLARE_PROGRAM(loop_fault);
DECLARE_PROGRAM(loop_control);
DECLARE_PROGRAM(loop_barrier);
DECLARE_PROGRAM(loop_atomic);
DECLARE_PROGRAM(loop_platform);
DECLARE_PROGRAM(loop_pressure);
extern const char loops_begin[], loops_finish[], loops_store[];

enum { PAGE = 1 << HV_TLB_PAGE_BITS, PAGES = 4 };
static _Alignas(PAGE) uint8_t ref[PAGES * PAGE], ram[PAGES][PAGE], stack[PAGE];
static HvMachine m;
static HvCpu init, native, jit;

static void reset(void) {
    for (size_t i = 0; i < sizeof ref; i++) ref[i] = (i * 13 + (i >> 7)) ^ (i >> 12);
}

static void user(HvCpu *cpu) {
    cpu->el = 0;
}

static void prepare(unsigned src, unsigned dst, unsigned count) {
    seed_cpu(&init, src + count, (uintptr_t)stack + PAGE / 2);
    init.x[0] = (uintptr_t)ref + src;
    init.x[1] = (uintptr_t)ref + dst;
    init.x[2] = count;
    init.x[3] = 1;
    init.x[6] = init.x[1];
    init.x[7] = 2;
    init.x[15] = 0xabcdef0000000000ull | count;
    init.nzcv = 0xb0000000;
    reset();
    for (int i = 0; i < PAGES; i++) memcpy(ram[PAGES - i - 1], ref + i * PAGE, PAGE);
}

static int check(const TestProgram *p, unsigned src, unsigned dst, unsigned count) {
    prepare(src, dst, count);
    if (p->start == loop_word) init.x[2] = 8 * (count - 1);
    run_native(p, &init, &native, reset);
    int bad = run_jit(&m, p, &init, &jit, user);
    bad |= compare_cpus(p->name, &native, &jit);
    bad |= jit.x[18] != init.x[18];
    for (int i = 0; i < PAGES; i++)
        if (memcmp(ram[PAGES - i - 1], ref + i * PAGE, PAGE)) bad = 1;
    if (bad) printf("%s: src %u dst %u count %u failed\n", p->name, src, dst, count);
    return bad != 0;
}

static HvBlock emit(const TestProgram *p, uint32_t flags) {
    HvBlock b = {.va = (uintptr_t)p->start, .pa = (uintptr_t)p->start, .flags = flags};
    if (hv_translate_block(&m, &b, p->start, ((uintptr_t)p->end - b.va) / 4)) abort();
    hv_translate_discard_slots(&m);
    return b;
}

/* The inner branch skips the register saves. The ordinary self-edge
   targets word zero. Check the actual code, including for rejected loops. */
static int optimized(const TestProgram *p, uint32_t flags) {
    HvBlock b = emit(p, flags);
    for (uint32_t i = 0; i < hv_translate_last_words(); i++) {
        uint32_t w = b.code[i];
        /* A CBZ in the flat layout can also go backwards, from a TLB
           recheck to the access. Only loop_zero has a CBZ back edge. */
        uint32_t cb = p->start == loop_zero ? 0x34000000 : 0x35000000;
        if ((w & 0xff000010) != 0x54000000 && (w & 0x7f000000) != cb) continue;
        int offset = (int32_t)(w << 8) >> 13;
        if (offset < 0 && -offset < (int)i) return 1;
    }
    return 0;
}

static int guards(const TestProgram *p) {
    int bad = optimized(p, HV_BLOCK_EL1) || optimized(p, HV_BLOCK_FPOFF);
    m.slow_mem = 1;
    bad |= optimized(p, 0);
    m.slow_mem = 0;
    m.trace = 1;
    bad |= optimized(p, 0);
    m.trace = 0;
    m.watch_va = 1;
    bad |= optimized(p, 0);
    m.watch_va = 0;
    m.watch_pa = 1;
    bad |= optimized(p, 0);
    m.watch_pa = 0;
    m.chain = 0;
    bad |= optimized(p, 0);
    m.chain = 1;
    m.stop_pc = (uintptr_t)p->start;
    bad |= optimized(p, 0);
    m.stop_pc = ~0ull;
    m.stop_pc2 = (uintptr_t)p->start + 8;
    bad |= optimized(p, 0);
    m.stop_pc2 = ~0ull;
    hv_knob[HV_K_TEST3] = 1;
    bad |= optimized(p, 0);
    hv_knob[HV_K_TEST3] = 0;
    hv_knob[HV_K_TEST2] = 1;
    bad |= optimized(p, 0);
    hv_knob[HV_K_TEST2] = 0;
    hv_knob[HV_K_HOIST] = 0;
    bad |= optimized(p, 0);
    hv_knob[HV_K_HOIST] = 1;
    if (bad) puts("hot loop ignored a guard");
    return bad;
}

/* The second store of iteration two faults. The first store must have
   completed even when the pair was initially checked as a group. */
static int fault(void) {
    const TestProgram p = TEST_PROGRAM(loop_fault);
    prepare(7, sizeof ref - 3, 3);
    m.stop_pc2 = 0x400;
    int bad = run_jit(&m, &p, &init, &jit, user);
    m.stop_pc2 = ~0ull;
    bad |= jit.pc != 0x400 || jit.elr_el1 != (uintptr_t)loops_store || jit.far_el1 != init.x[6] + 3;
    bad |= jit.x[0] != init.x[0] + 2 || jit.x[6] != init.x[6] + 2 || jit.x[7] != ref[8] || jit.x[15] != 2;
    bad |= (jit.spsr_el1 & 0xf0000000) != 0x20000000;
    bad |= memcmp(jit.x + 9, init.x + 9, 3 * sizeof(uint64_t)) != 0;
    bad |= ram[0][PAGE - 3] != ref[7] || ram[0][PAGE - 2] != ref[7] || ram[0][PAGE - 1] != ref[8];
    if (bad) puts("imprecise memory abort");
    return bad;
}

/* An exit request on entry must be handled at the first back edge.
   Check both answers to CB(N)Z, the borrowed x0 and incoming NZCV. */
static int interrupted(unsigned count) {
    const TestProgram p = TEST_PROGRAM(loop_borrow);
    prepare(16, 2 * PAGE, count);
    /* Stop before the harness's unconditional branch, which an ordinary
       superblock can include on fallthrough from CBNZ on a stolen register. */
    m.stop_pc = (uintptr_t)p.start + 16;
    HvBlock b = emit(&p, 0);
    m.stop_pc = ~0ull;
    hv_cpu_reset(&jit, &m);
    user(&jit);
    memcpy(jit.x, init.x, sizeof jit.x);
    jit.sp = init.sp;
    jit.nzcv = init.nzcv;
    jit.exit_req = 1;
    hv_fp_enter(&jit);
    hv_enter(&jit, b.code);
    hv_fp_leave(&jit);
    int bad = jit.pc != b.va + (count == 1 ? 16 : 0) || jit.x[15] != count - 1 ||
              jit.x[0] != init.x[0] || jit.x[9] != init.x[10] + init.x[11] || jit.nzcv != init.nzcv;
    if (bad) printf("interrupt on count %u failed\n", count);
    return bad;
}

/* Interrupt a warm scalar copy, then invalidate both translations.
   The resumed block must see the new data and recalculate both addresses. */
static int resume_copy(unsigned count) {
    const TestProgram p = TEST_PROGRAM(loop_byte);
    prepare(16, 2 * PAGE, count);
    HvBlock b = emit(&p, 0);
    hv_cpu_reset(&jit, &m);
    user(&jit);
    memcpy(jit.x, init.x, sizeof jit.x);
    jit.sp = init.sp;
    uint64_t pa;
    if (hv_mmu_access(&jit, init.x[0], HV_ACC_READ, 0, &pa) ||
        hv_mmu_access(&jit, init.x[1], HV_ACC_WRITE, 0, &pa)) return 1;
    jit.exit_req = 1;
    hv_fp_enter(&jit);
    hv_enter(&jit, b.code);
    hv_fp_leave(&jit);
    int bad = jit.pc != b.va + (count == 1 ? 16 : 0) || jit.x[0] != init.x[0] + 1 ||
              jit.x[1] != init.x[1] + 1 || jit.x[2] != count - 1 || jit.x[6] != ref[16] ||
              ram[1][0] != ref[16] || jit.nzcv != (count == 1 ? 0x60000000 : 0x20000000);
    if (count > 1 && !bad) {
        hv_tlbi_drop_remote_va(&jit, init.x[0], 0);
        hv_tlbi_drop_remote_va(&jit, init.x[1], 0);
        ram[3][17] ^= 0xff;
        jit.exit_req = 0;
        m.stop_pc = (uintptr_t)p.end;
        bad |= hv_run(&jit) != HV_EXIT_HALT || jit.x[2] != 0 || jit.x[6] != ref[15 + count] ||
               memcmp(ram[1], ram[3] + 16, count) != 0;
    }
    if (bad) printf("copy interrupt on count %u failed\n", count);
    return bad;
}

int main(void) {
    if (hv_machine_init(&m, 16 << 20)) return 1;
    const char *setting = getenv("HV_HOT_LOOPS");
    if (hv_knob[HV_K_HOT_LOOPS] != (setting ? atoi(setting) : 1)) {
        puts("unexpected hot loop setting at startup");
        return 1;
    }
    hv_machine_add_ram(&m, (uintptr_t)loops_begin, loops_finish - loops_begin, (void *)loops_begin, 1);
    for (int i = 0; i < PAGES; i++)
        hv_machine_add_ram(&m, (uintptr_t)ref + i * PAGE, PAGE, ram[PAGES - i - 1], 0);
    static const TestProgram yes[] = {TEST_PROGRAM(loop_rgb), TEST_PROGRAM(loop_pair), TEST_PROGRAM(loop_byte),
        TEST_PROGRAM(loop_word), TEST_PROGRAM(loop_same_base), TEST_PROGRAM(loop_refill), TEST_PROGRAM(loop_zero),
        TEST_PROGRAM(loop_lane), TEST_PROGRAM(loop_math), TEST_PROGRAM(loop_borrow), TEST_PROGRAM(loop_fault)};
    static const TestProgram no[] = {TEST_PROGRAM(loop_control), TEST_PROGRAM(loop_barrier), TEST_PROGRAM(loop_atomic),
        TEST_PROGRAM(loop_platform), TEST_PROGRAM(loop_pressure)};
    hv_knob[HV_K_HOT_LOOPS] = 1;
    hv_knob[HV_K_TEST2] = hv_knob[HV_K_TEST3] = 0;
    hv_knob[HV_K_HOIST] = 1;
    int failed = guards(yes);
    for (size_t i = 0; i < sizeof no / sizeof *no; i++)
        if (optimized(&no[i], 0)) { printf("%s: unexpectedly optimized\n", no[i].name); failed++; }
    for (int mode = 0; mode < 4; mode++) {
        hv_knob[HV_K_GROUPS] = hv_knob[HV_K_SUPERBLOCKS] = mode >> 1;
        hv_knob[HV_K_JIT_GATHER] = hv_knob[HV_K_JIT_REFILL] = hv_knob[HV_K_LOAD_FORWARD] = mode >> 1;
        hv_knob[HV_K_HOT_LOOPS] = mode & 1;
        hv_flush_blocks(&m);
        for (size_t i = 0; i < sizeof yes / sizeof *yes; i++) {
            const TestProgram *p = &yes[i];
            if (optimized(p, 0) != (mode & 1)) { printf("%s: unexpected code in mode %d\n", p->name, mode); failed++; }
            failed += check(p, 16, 2 * PAGE + 16, 1);
            failed += check(p, 3, 2 * PAGE + 1, 237);
            failed += check(p, PAGE - 9, 3 * PAGE - 5, 143);
            failed += check(p, 16, 19, 113);
            failed += check(p, 32, 32, 55);
        }
        failed += fault();
        failed += interrupted(1);
        failed += interrupted(17);
        failed += resume_copy(1);
        failed += resume_copy(17);
    }
    printf("Hot loops: %d failures\n", failed);
    return failed != 0;
}
