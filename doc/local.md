# Reviewed local comparison

`local-u32-v1` is a protocol for exercising the lab pipeline, **not a publishable benchmark**. No host changes, frequency control, isolation, thermal monitoring, toolchain pinning or qualification are provided. Results are specific to these two builds, this generated input and this local run. They say nothing definitive about a language.

## Trust and selection

Only run on a trusted Linux x86-64 system with GCC, Rust 2021-capable `rustc`, GNU binutils, diffutils, grep, coreutils and `lscpu`. Use an isolated environment without credentials or network access, a trusted PATH and a stationary checkout. Review the exact sources, toolchain and driver first. **There is no sandbox.** Compilation and execution inherit the caller's environment and privileges. `--reviewed` is an explicit acknowledgement, not an automated security check. Never use it in a PR job or on untrusted submissions.

From a built runner checkout, use a fresh directory per invocation:

```sh
# fixtures and generated input, no timing
mach run . -- verify --reviewed ../plindex sum-u32 strict out/verify-sum

# separate build, same verification, then local samples
mach run . -- local --reviewed ../plindex sum-u32 strict out/local-sum

# offline, no compiler, subprocesses, data checkout or executable loading
mach run . -- analyze out/local-sum
```

Select `sum-u32`, `count-nonzero-u32` or `linear-search-zero-u32` v1 and `strict`, `idiomatic` or `optimized`. Both C and Rust must exist at the exact same goal. No fallback to another goal, revision or language. Discovery and plan resolution remain read-only. A plan does not configure this fixed local protocol. The public fixtures are correctness cases, **not** the timed workload.

## Build and verify

The runner creates the directory with mode 0700 and refuses to reuse it. It writes the exact selected sources, contract, fixtures and embedded [driver](u32.md). The Rust adapter exposes a C ABI over the driver's non-null, aligned input without copying. The driver object is identical across both links. Both builds request baseline x86-64, optimization level 3 and no cross-language LTO. This does not guarantee matching optimization passes, safety checks or instructions. The mach CLI itself targets x86-64-v3 on Linux.

- `selection.txt`, `kernel.id`, `goal.id`, `kernel.json`, `spec.md`, `fixtures.txt`, `impl.c`, `submission.rs`, `adapter.rs` and `u32.c` identify the inputs.
- `host.txt`, `tools.txt`, `commands.log` and `diagnostics.log` record host details, compiler versions, executed recipes and diagnostics. `SHA256SUMS` covers the input, object and binary files named inside it. It is not a signature.
- `c.asm` and `rust.asm` disassemble the selected entry point in the linked binaries. `assembly.diff` compares the versions without absolute instruction addresses or raw bytes. Inspect callees separately for a non-inlined body. This is static disassembly, not an execution trace.
- `c.verify` and `rust.verify` must each read `ok` with a newline. Both programs must return success. Compilation, linking and individual binary invocations have a 60-second timeout with a two-second kill grace period.

## Collect and replay

After verification the runner writes `schedule.csv` before launching any sample process. A seeded shuffle of six C-first and six Rust-first rounds gives a fixed order for reproducibility. Each batch uses a new process and the same warmed, generated 65,536-element input. The timer covers 256 calls, not process startup, data preparation or verification. Each `<round>-<language>.ns` contains one total in decimal nanoseconds. There are no retries or discarded outliers. The first failure stops the run and leaves the directory for inspection.

`samples.csv` is written only after all 24 batches succeed. Its rows carry the protocol, selection, round, first language, calls and both batch totals. `analyze` requires the two verification markers, exact schedule, all 24 raw files and byte-for-byte agreement with a reconstructed table. It recalculates the [paired summary](analysis.md). This detects incomplete or inconsistent records, not fabrication. Replay does not authenticate the machine, binary provenance or authorship and never promotes a local run to [qualified evidence](qualification.md).
