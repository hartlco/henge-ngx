# Hot ARM64 loops in Henge

Hot loops is on by default in the app and command-line engine on `main`
([#66](https://github.com/hartlco/henge-ngx/issues/66)). Henge keeps an
explicitly saved Off setting. To opt out, turn off **Settings → Performance →
Hot loops (experimental)**, shut down the virtual Mac and start it again.
Resuming a paused session keeps its old settings. On the command line, set
`HV_HOT_LOOPS=0`. In the app, a value in `Documents/henge-env.txt` overrides
the switch on each start.

The published test builds [275](https://builds.hartl.co/apps/henge-ios/builds/0.4.0-275)
and [277](https://builds.hartl.co/apps/henge-ios/builds/0.4.0-277) both default
to Off. Only the loop changes from 275 are included on `main`.

## Try it on an iPad

1. Enable JIT as usual and turn **Settings → Performance →
   Hot loops (experimental)** off. Keep Grouped memory accesses and Superblocks
   on. Remove any `HV_HOT_LOOPS` override from `henge-env.txt` for this test.
2. Put the supplied `Henge-Loops.zip` in **Files → On My iPad → henge-ngx →
   Shared**. In the virtual Mac, copy it from **My Shared Files** in Finder to
   the Desktop and expand it there. Use the same extracted folder for every run.
3. Let login activity settle. Double-click `Run.command` or run
   `bash ~/Desktop/Henge-Loops/Run.command` in Terminal. Save the five times,
   both PASS lines and the PDF checksum.
4. Shut down the Mac, enable Hot loops in Henge and start the same Mac again.
   Repeat the test, then repeat once more with the switch off. Keep the
   display, power state, memory, code cache and other settings unchanged.
   A paused session keeps its existing settings.
5. Compare the same rows across runs. Lower milliseconds are better. The
   control uses the same RGB conversion with different registers. If its time
   changes substantially, let the iPad cool and repeat. The PDF checksum should
   stay the same on that guest. Also try the same large PDF or photo export,
   watching for rendering errors, stalls, input lag and heat. Disable the
   switch and restart the Mac to go back.

The guest kit needs no compiler or network. Its [runner](../tests/bench_hot_loops.sh)
uses generated data in a temporary directory. To build it from source on
Apple silicon, run `make build/bench_hot_loops build/bench_daily`. Copy both
executables and the runner to the same folder in the Mac guest. Run
`bash bench_hot_loops.sh` from that folder. Each microbenchmark checks its
output against the expected bytes. The PDF test searches the text, renders
12 thumbnails and six zoomed pages, and reports a digest of those images.

## How it works

The [translator](../core/translate.c) normally keeps guest x6, x7 and x15 in
the CPU structure, leaving three host registers for address translation.
With `HV_HOT_LOOPS=1`, it examines the first conditional branch of a user
block. A B.cond, CBZ or CBNZ returning to its start can keep those values in
otherwise unused registers for the entire loop. The check is structural.
There are no runtime profiling counters in the build.

* The loop body has 2–32 instructions. The planner records explicit general
  register operands in a private snapshot. It rejects helpers, atomics,
  internal branches, x18/x28 operands, insufficient registers and vector-only
  memory loops. Existing SIMD stream code keeps its own path. Tracing,
  watchpoints, breakpoints in the loop, forced slow memory and alternative
  scratch modes retain ordinary translation.
* The entry saves the borrowed registers and loads their loop values. A taken
  branch skips that setup. A scalar load and store with post-increment on
  distinct ordinary bases can use x6 directly. The two address checks only
  require x7 and x15. A common base can lead to grouping and needs the
  general path.
* The loop still checks for a stop request on every iteration. Both outcomes
  of an interrupted branch, ordinary fallthrough and memory helpers see the
  canonical register state. A helper receives the original instruction at
  its original guest PC. Both the TLB refill retry and the normal helper
  return restore the loop mapping. Page checks, access order, writeback and
  the failed-group path remain in the regular memory emitter.

The [tests](../tests/test_hot_loops.c) compare [assembly fixtures](../tests/hot_loops_programs.S)
with native ARM64 and check the emitted back edge. Run `make test` and
`HV_HOT_LOOPS=0 make test` on an Apple silicon Mac. The focused test runs
both switch positions with grouping and superblocks disabled and enabled.
It exercises overlapping buffers, reversed pages, register pressure, CBZ and
CBNZ, pending exits, invalidation, helper returns and a precise store fault.
The [app settings test](../tests/test_engine_tuning.swift) checks the fresh
default, saved choices and adding and removing file overrides between starts.

## iPad comparison

The iPad ran one session per build and switch position. Times are in
milliseconds. The RGB, copy and warm PDF results are medians of five runs
within each session. The first and repeat totals each cover a document, a PDF
and Quick Look thumbnails.

| Workload | 275 off | 275 on | 277 off | 277 on |
|---|---:|---:|---:|---:|
| RGB conversion | 22.02 | 15.77 | 22.87 | 15.79 |
| RGB control | 14.63 | 15.28 | 15.69 | 15.70 |
| Large copy | 15.60 | 15.47 | 16.68 | 15.47 |
| Short copies | 16.61 | 17.49 | 17.76 | 17.46 |
| Warm PDF | 335.92 | 319.21 | 348.99 | 341.29 |
| First total | 932 | 923 | 944 | 966 |
| Repeat total | 796 | 761 | 808 | 817 |

RGB conversion took about 28% less time on 275 and 31% less on 277.
Both checksums matched across all four sessions. Short copies took longer
on 275 with the switch on, and the launch totals moved in opposite directions
across builds. The results support the targeted RGB improvement. They do
not establish a general desktop gain or a benefit from 277's additional JIT
changes. Battery use, thermals and input latency were not measured.

## Mac-hosted measurements

An instrumented build profiled a disposable macOS 15.6.1 guest on an Apple M4
Mac. The host ran four guest CPUs with 4 GB of RAM and a 512 MB code cache.
The timed builds had the instrumentation removed. These are Mac-hosted
measurements. iPad power, thermals and input latency still need device tests.

An offline replay of 140,564 captured user-mode loop translations, including
retranslations, selected 4,852. The emitted code and literal pools grew from
59,797,728 to 59,881,824 bytes (+0.14%). The hot portions grew by 1,240 bytes.
These are sizes for the captured loop prefixes through their back edges.
They do not estimate the size change of a whole macOS session.

For one common RGB loop, the repeated fast path went from 67 to 45 host
instructions. A scalar copy went from 24 to 22. A separate prototype that
checked the remaining page range up front helped long copies but slowed
very short ones. In over 150 million recorded entries to the two common
copy loops, all had one to seven iterations remaining. Build 275 uses
direct register forwarding for these short copies.

### Paired runs

Two fresh boots used opposite trial orders, Off–On–On–Off–On–Off–Off–On
and its reverse. The host set `HV_HOT_LOOPS` through the input controller at
each trial, waited for confirmation and allowed three seconds after the
translation cache flush. Each trial primed the guest apps before timing.
The [trials](hot-loops.csv) record milliseconds. The first four tests use
five measured samples per trial. [vImage](../tests/bench_vimage_rows.c)
uses eight per mode. PDFKit, the typeset document, Quick Look and image
export each use five. Each table entry is the median of eight trial
medians for that setting. Time change is the ratio of those medians minus
one. The final column counts adjacent pairs that took less time with the
switch on.

| Workload | Off, ms | On, ms | Time change | Faster pairs |
| --- | ---: | ---: | ---: | ---: |
| RGB conversion loop | 24.12 | 15.64 | −35.1% | 8/8 |
| Large byte copy | 17.02 | 15.13 | −11.1% | 8/8 |
| One-to-seven-byte tails | 17.88 | 17.06 | −4.6% | 8/8 |
| Same RGB work, ordinary registers | 15.85 | 15.76 | −0.6% | 2/8 |
| vImage RGB P3 to sRGB, full frame | 6.14 | 5.71 | −7.1% | 7/8 |
| vImage BGRA P3 to sRGB, full frame | 7.54 | 7.00 | −7.1% | 8/8 |
| PDF search, thumbnails and zoom | 348.26 | 335.58 | −3.6% | 5/8 |
| Typeset document | 129.82 | 127.69 | −1.6% | 2/8 |
| Quick Look thumbnails | 299.00 | 283.00 | −5.4% | 6/8 |
| sips resize and color conversion | 507.00 | 376.50 | −25.7% | 7/8 |

The most consistent application result was full-frame BGRA color conversion.
All eight pairs improved. The RGB microbenchmark also improved every time.
Its control performs the same conversion using ordinary registers and was
within 1% across medians. Large byte copies show the sustained throughput
of the register change. Short copies better represent the observed tails.

The PDF, Quick Look and export tasks also include process startup and work
in system services. Treat those measurements as exploratory. For example,
the image export time changed by anywhere from −71% to +59% across pairs.
The typeset document was slower in six pairs even though its overall median
was slightly lower. These results do not establish a general desktop speedup.

All 16 trials checked 48 rendered images each. The vImage checksums agreed
across switch positions and the packaged kit gave the same PDF checksum
in all four validation runs. In a separate deterministic stress test,
384 generated instruction sequences ran with four combinations of grouping
and superblocks, on both overlapping and page-crossing inputs. All 3,072
comparisons matched native ARM64.

The focused suite also passed with AddressSanitizer and UndefinedBehaviorSanitizer
on the translator and UndefinedBehaviorSanitizer on the MMU. The MMU refill
path keeps guest SIMD registers live and is compiled with
`-mgeneral-regs-only`. Adding AddressSanitizer to that file produced the
same guest q0 mismatch with the original and new translators. The iOS release
uses the normal MMU build.
