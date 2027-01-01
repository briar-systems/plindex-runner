# plindex-runner

`plan` validates one [Plan v1](https://github.com/briar-systems/plindex/blob/main/doc/plan.md) file and prints the selection as a dry run. It does not build, run or measure kernels.

## Try the catalog example

With Mach 8.29 or newer in the 8.x series and [plindex](https://github.com/briar-systems/plindex) checked out beside this directory:

```sh
mach dep pull .
mach build .
mach run . -- plan ../plindex/examples/plan.json
```

```text
dry run: schema=1 kernel=sum-u32 version=1 workload=edge language=c goal=strict target=linux-x86_64 isa=x86-64-v1 threads=1
```

The runner requires all nine fields exactly once and rejects unknown fields. It supports one thread on `linux-x86_64` with `x86-64-v1` through `x86-64-v4` or `native`. The goal must be `strict`, `idiomatic` or `optimized`. The catalog checks whether the IDs exist and belong together. A valid selection does not qualify the host or authorize execution.

The CLI exits with `0` on success, `1` for a rejected plan or I/O failure and `2` for incorrect usage. Run `mach test .` for unit tests. See the [lab design](doc/index.md) for the planned measurement process.
