# Paired ARM64 TLB lookups

Keep henge-ngx's [single-access address check](https://github.com/hartlco/henge-ngx/blob/f1f47cac991c3f9aa93c7eec9ed13d58a71c9da9/core/translate.c#L1450)
([#65](https://github.com/hartlco/henge-ngx/issues/65)). Loading the permission
tag and host address adjustment together cost more CPU time on all eight
workloads. Source-text LZ4 was slower in every round.

[SwiptermKit](https://github.com/swipt-automation/SwiptermKit/blob/41634cd2571ace5a4d97f868bfe35ad1a938dc88/VMM/cpu/cpu_jit.inc#L906-L951)
reserves registers for separate read and write tables. henge-ngx shares a 32-byte
entry. The prototype reordered that entry so one ARM64 `LDP` could fetch the
adjustment and either permission tag. It needed extra address arithmetic in
user mode. The layout control used the reordered entry with two scalar loads.
The measurements below apply to these henge-ngx variants.

## Method

The baseline was henge-ngx `f1f47cac991c` on an Apple M4 Mac running macOS 27.3.
The JIT ran ARM64 guest code with translation enabled. EL0 denotes user mode
and EL1 denotes kernel mode. Each codec decoded 2 MiB of source text, ARM64
code, sparse pages, records or dictionary data. A recursive tree traversal
exercised stack accesses. Each run checked the output against reference bytes.

Each workload ran 12 rounds with balanced variant order. After one warmup,
each run averaged two measured passes. Baseline columns show median process
CPU time in milliseconds and median host cycles in millions. Changes are the
median of the 12 within-round percentage changes from the baseline. Positive
values mean more time or cycles.

## Reordered entry and paired load

| Guest workload | Mode | Base ms | Base M cycles | Layout CPU | Layout cycles | Pair CPU | Pair cycles |
|---|---|---:|---:|---:|---:|---:|---:|
| LZ4, source text | EL0 | 40.75 | 170.47 | −0.70% | −1.01% | +41.32% | +45.51% |
| Inflate, source text | EL0 | 25.46 | 111.93 | −0.47% | −0.89% | +4.22% | +4.46% |
| Recursive tree | EL0 | 1.53 | 6.57 | −0.42% | −0.12% | +2.67% | +3.26% |
| WKdm, records | EL1 | 38.59 | 158.69 | −0.11% | −0.08% | +0.54% | +0.75% |
| LZ4, ARM64 | EL1 | 30.68 | 126.45 | −0.91% | −0.73% | +0.07% | +1.39% |
| LZ4, sparse pages | EL1 | 11.06 | 45.09 | −0.03% | +0.32% | +7.89% | +9.39% |
| WKdm, dictionary | EL1 | 116.54 | 495.46 | +0.49% | +0.37% | +9.43% | +9.03% |
| Inflate, ARM64 | EL0 | 33.22 | 145.74 | −1.03% | −0.14% | +3.36% | +2.76% |

## Earlier scalar load

A second trial kept the original layout and loaded the host adjustment
before checking the tag. It used its own baseline in each round.

| Guest workload | Mode | Base ms | Base M cycles | Early CPU | Early cycles |
|---|---|---:|---:|---:|---:|
| LZ4, source text | EL0 | 40.77 | 169.17 | +0.06% | +1.00% |
| Inflate, source text | EL0 | 25.30 | 111.02 | −1.12% | −0.91% |
| Recursive tree | EL0 | 1.53 | 6.56 | +0.77% | +0.61% |
| WKdm, records | EL1 | 38.71 | 158.67 | +1.56% | +1.00% |
| LZ4, ARM64 | EL1 | 30.32 | 125.21 | +1.45% | +1.72% |
| LZ4, sparse pages | EL1 | 10.95 | 45.03 | +1.54% | +1.54% |
| WKdm, dictionary | EL1 | 117.62 | 497.03 | +8.48% | +7.86% |
| Inflate, ARM64 | EL0 | 33.62 | 145.59 | −0.64% | −0.59% |

## When to revisit

The original, paired and early-load builds passed the JIT, memory, MMU,
stream, native-call and exception suites. Revisit this only with a way to
avoid the extra address calculation. Keep a layout-only control and test
read and write permissions, cross-page accesses, refills and exceptional
exits with both TLB layouts. Require repeatable gains on representative
guest workloads and compare on a physical iPad before adopting a replacement.
