# plindex-runner

Discover a local [plindex](https://github.com/briar-systems/plindex) checkout and resolve a benchmark plan to an actual source file. Both operations are read-only. Neither builds, runs or measures a submission.

## Quickstart

With mach 8.30.0 and `plindex` checked out beside this directory:

```sh
mach dep pull .
mach build .
mach run . -- discover ../plindex
mach run . -- facts ../plindex
mach run . -- emit ../plindex filter-nonzero-u8 strict out/filter-source
```

`discover` validates the [directory layout](https://github.com/briar-systems/plindex/blob/main/doc/layout.md) and prints a deterministic inventory. `plan` also checks all nine [Plan v1](https://github.com/briar-systems/plindex/blob/main/doc/plan.md) fields and requires a matching workload and implementation. Supply your own plan file and the checkout root explicitly, for example `mach run . -- plan /path/to/plan.json ../plindex`. The plan’s location does not determine which index is read.

`facts` prints [typed answers, citations and measured source counts](doc/facts.md) as TSV. `emit` writes generated C, Rust and mach sources and verification fixtures to a fresh directory without compiling or executing any submission. Run it from this project root after pulling dependencies. See the [native lab](doc/lab.md) for host requirements.

The dry run supports one thread on `linux-x86_64` with `x86-64-v1` through `x86-64-v4` or `native`. A valid selection does not qualify the host or authorize execution.

## Score calculations

Use `mach run . -- score <matrix.tsv>` to [replay a matched scorecard](doc/scoring.md). This read-only calculator handles per-task and dimension ranks, missing evidence and the `balanced-v1` overall score. It does not qualify or publish measurements.

## Reviewed local runs

For the [native lab](doc/lab.md), review the sources first. On Linux x86-64 use `mach run . -- lab --reviewed ../plindex sum-u32 strict out/my-run` for C, Rust and mach. Append `isolated`, `interop` or `end-to-end` to select another boundary. The lab records linked assembly, every sample and [separate hardware counter passes](doc/counters.md). **No sandbox, no qualified results.**

On Linux x86-64, the separate [local workflow](doc/local.md) can build and verify reviewed C and Rust pairs, collect unqualified measurements and replay the raw evidence. **No sandbox. Never run untrusted code.** See the [shared driver](doc/u32.md) and [analysis method](doc/analysis.md).

Exit status is `0` on success, `1` for invalid data, execution or I/O failure and `2` for incorrect usage. Run `mach test .` for unit tests. See the [lab design](doc/index.md) for the planned measurement process.
