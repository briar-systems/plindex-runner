# Native laboratory: lab-native-v2

This is an **unqualified local experiment**, not a publication or a source of ranked results. It compiles and executes arbitrary code as you, without a sandbox. Review the exact sources, toolchain, environment and checkout first. Never run submissions from a PR automatically.

On Linux x86-64, use mach 8.30.0, GCC, rustc (edition 2021), GNU binutils, coreutils, diffutils, sed, grep, lscpu and a POSIX shell. Linux perf with `stat` FIFO control and Bash are optional for counters. The supervisor uses the project target. The three worker builds request baseline x86-64, not the supervisor's ISA.

```sh
mach build .
mach run . -- lab --reviewed ../plindex sum-u32 strict out/my-run
cat out/my-run/lab.tsv
cd out/my-run
sha256sum -c SHA256SUMS
less rust-mach.diff
```

Supply an existing parent and a **new** directory each time. Select `filter-nonzero-u8`, `sum-u32`, `count-nonzero-u32` or `linear-search-zero-u32` v1 and `strict`, `idiomatic` or `optimized`. All three reviewed sources are required. An optional last argument chooses exactly one [context](https://github.com/briar-systems/plindex/blob/main/doc/methodology.md):

| Argument | Worker and boundary |
| --- | --- |
| `native` (default) | C, Rust and mach each call their own kernel directly. Normal inlining and specialization are allowed. |
| `isolated` | Same-language worker. Add GCC `noinline,noipa`, Rust `inline(never)` or mach `inline("never")` to a staged copy. Require a linked call to the kernel. Other optimizations may remain. |
| `interop` | One separately compiled C caller object with no LTO. Direct C entry, Rust slice adapter or mach export. Require the linked call. |
| `end-to-end` | The native executable, timed by the supervisor from just before spawn until wait returns. Includes process management, input, decoding, copies, one batch, mutation checks, output and exit. Parent file setup and answer checks are outside. |

The public implementations do not change. The workers may use platform services for I/O and timing. Neither a C ABI kernel nor a foreign dispatch is required for the native paths. The older [local-u32-v1 workflow](local.md) has a different workload and analysis. Its `analyze` command does not consume lab directories.

## Inspect without running submissions

From the runner root on Linux x86-64 or Darwin AArch64, use `emit` with a fresh output path. It writes the native worker sources and public verification frame without launching a compiler or worker. It copies the runner's realized std dependency into the worker project. The optional last command below cross-builds only the reviewed mach worker. A cross-build is not a second host run.

```sh
mach dep pull .
mach run . -- emit ../plindex filter-nonzero-u8 strict out/filter-source
tail -10 out/filter-source/worker/src/main.mach
mach build out/filter-source/worker -t darwin-aarch64 -a worker -p release
```

`src/generate.mach` specializes `driver.c`, `driver.rs` and `worker/src/main.mach` from the validated signature. Each embeds its language's reusable `drivers/` runtime. Only the generated `pli_batch` loop names the operation at the call site. The kernel stays in its own source file with no required exports or foreign declarations. For example, the mach filter call is `results[i] = filter_nonzero_u8(rows[i].values, rows[i].n, rows[i].out)`.

`src/workers.mach` owns the compiler recipes. `src/host.mach`, `src/launch.mach`, `src/counters.mach` and `host/` provide staging, process services, assembly inspection, the C monotonic clock and Linux counter control. Rust and mach use standard-library monotonic clocks. `*.clock.ns` saves 1,024 back-to-back clock deltas per worker, not a correction to subtract. `clock-resolution.ns` records the declared POSIX clock resolution. It is not a precision guarantee for Rust or mach.

Only Linux x86-64 has the full measurement backend. Keep the legacy workflow until both shapes have run natively on two operating systems in at least two languages and its verification and replay requirements are covered. Mutable inputs, worker-allocated results and managed-runtime measurement need explicit new contracts before admission.

## Paired workload and checks

`fixtures.bin` and `batch.bin` each start with little-endian u32 words: row count (1 to 256), padded width (1 to 65536), and one logical length per row. Flat row-major data follows, zero-padded to width in bytes for the filter or little-endian u32 words otherwise. Empty input rows are valid. Each worker must return exactly one unsigned decimal u64 and LF per row. The runner checks a reverse-scan reference against the public answers, then checks all three workers on all fixtures and the full generated frame before timing. A mismatch stops the run. It also checks every timed output and every successful counter launch.

For the filter, an independent reverse scan counts the result and fills the prefix backwards. `fixtures.payload` and `batch.payload` preserve the expected guarded rows. The worker reads the active image as `payload.expected`. Each row has 16 leading guard bytes, the logical output, padding to width and 16 trailing guard bytes. Guards and padding are `0xA5`. Each logical span starts at zero. Compare the complete image after each batch, including the untouched suffix, and reject any change to the input. Allocation, reset and checking are outside kernel timing.

The measured frame has **64 distinct rows of 65,536 elements** (4 MiB for bytes, 16 MiB for u32), reused across all launches. `src/workload.mach` uses the high half of successive std.rand outputs seeded with `(0x706c696e646578, 0x753332, 0x6261746368, 1)`. Counting and filtering force a zero for an even draw. Filtering keeps only the low byte of the high half. Search replaces random zeros with ones, then inserts one zero at a drawn position except in every fourth row starting at row zero, where no match exists. A search need not read the entire payload. The actual bytes and expected answers are retained, so replay does not depend on an installed PRNG version.

Each round uses a fresh process per language. All six orders occur twice, shuffled by the recorded algorithm in `src/lab.mach` with seed `(0x706c696e646578, 0x753332, 0x6f72646572, 1)`. For warm measurements, each process prepares the arguments, runs one warmup batch, checks inputs and any guarded output, resets the output, then invokes the non-inlined `pli_batch` again between monotonic clock reads. The loop, calls and result stores are **inside**. Checks, setup and serialization are **outside**. Warmup results must match all measured results. Do not infer a particular cache state. No overhead subtraction, trimming or retrying. A batch time is not single-call latency.

[Counter passes](counters.md) start only after all 36 samples. They never replace timing samples. Hardware and software event availability varies. No perf permission, affinity, clock speed, governor, SMT or turbo setting is changed. No host qualification, confidence claim or language ranking follows from this experiment.

## Evidence

- `selection.txt`, `kernel.json`, `spec.md`, `original.*`, staged driver and submission files, `host.txt`, `tools.txt`, `build.log`, `commands.log`, `diagnostics.log` and `SHA256SUMS` describe the build and inputs. The checksum list is verified after capture. It is not an attestation.
- `*.bin` includes both input frames and the three measured binaries. Inspect `*.asm` for the linked caller, `*.full.asm` for all code, and `*.txt` and pairwise `*.diff` for normalized caller and matching kernel symbols. A symbol can exist without being called. Follow actual control flow, including any other helpers, in the full disassembly.
- `*.expected`, `*.verify`, `schedule.csv`, `<round>-<language>.out` and `.ns`, and `perf-*` preserve independent answers, raw outputs, timings and counters. Each build and measured invocation has a 60-second limit. Keep failed directories for diagnosis.
- `lab.tsv` is written last. One fixed header and three rows, UTF-8 with tabs and LF. All times are positive batch nanoseconds. `samples_ns` preserves the 12 round totals in order. `median_ns` is the floor of the midpoint of the sorted central pair, with minimum and maximum beside it. Counter cells are absolute totals or `na`, not rates. Only the paired cycles and instructions support IPC. The TSV is an optional site preview, not a substitute for the evidence directory.
