# plindex-runner

Discover a local [plindex](https://github.com/briar-systems/plindex) checkout and resolve a benchmark plan to an actual source file. Both operations are read-only. Neither builds, runs or measures a submission.

## Quickstart

With mach 8.30.0 and `plindex` checked out beside this directory:

```sh
mach dep pull .
mach build .
mach run . -- discover ../plindex
mach run . -- plan ../plindex/examples/plan.json ../plindex
```

`discover` validates the [directory layout](https://github.com/briar-systems/plindex/blob/main/doc/layout.md) and prints a deterministic inventory. `plan` also checks all nine [Plan v1](https://github.com/briar-systems/plindex/blob/main/doc/plan.md) fields and requires a matching workload and implementation. The example selects `impl/c/sum-u32/v1/strict.c` for `edge`.

The dry run supports one thread on `linux-x86_64` with `x86-64-v1` through `x86-64-v4` or `native`. A valid selection does not qualify the host or authorize execution.

Exit status is `0` on success, `1` for invalid data or I/O failure and `2` for incorrect usage. Run `mach test .` for unit tests. See the [lab design](doc/index.md) for the planned measurement process.
