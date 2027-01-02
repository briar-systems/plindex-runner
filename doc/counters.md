# Linux counter passes

Call `counters.capture` after all timed samples, once per language and measurement context in the private evidence directory. These are **separate executions**, not observations of the timed processes. Use only reviewed executables and runner-owned shell literals. The runner does not change permissions, request elevated access or configure the host.

## Measurement window

Each pass starts a fresh process with `batch.bin` on stdin. The two contexts measure different work:

- `whole=false` runs `<executable> counters` under `perf stat -D -1 --control=fifo:control,ack`. After warmup and reset the worker signals ready (`R`) and waits for go (`G`). The Linux supervisor in `host/linux/bridge.sh` enables events and waits for perf to acknowledge before sending go. The worker runs the batch, signals done (`D`) and waits for a second `G` after the supervisor disables events and receives acknowledgement. Only the supervisor speaks the perf protocol. Each pass owns its FIFOs. Do not run concurrently in the same directory.
- `whole=true` runs `<executable> end-to-end` under perf without FIFOs. This includes process startup, input handling, computation, output and teardown, not the runner's work to launch perf or validate stdout. The hardware events still count only user space.

Each gated pass has a matching `perf-<language>-control-<pass>` launch. It performs the same warmup and handshake but skips the batch in the window and returns the checked warmup results. Read its raw `.stat` and `.status` beside the corresponding measurement. The window includes synchronization and worker bookkeeping. Counts are neither kernel-only nor control-subtracted. End-to-end counts cover the entire process and have no empty-window control.

For every zero exit from `perf stat`, stdout must match the expected batch output byte for byte, including line endings. A mismatch or failure to read that output fails the run even if counters are missing.

## Reading a row

The result is nine tab-separated cells without a terminator. Each is a raw unsigned event total for a single batch or `na`. Only the first two events share a launch. The remaining seven run individually to reduce contention for hardware counters.

| Cell | Column | Requested event | Pass |
| ---: | --- | --- | --- |
| 1 | `cycles` | `cycles:u` | `ipc` |
| 2 | `instructions` | `instructions:u` | `ipc` |
| 3 | `branches` | `branches:u` | `3` |
| 4 | `branch_misses` | `branch-misses:u` | `4` |
| 5 | `cache_references` | `cache-references:u` | `5` |
| 6 | `cache_misses` | `cache-misses:u` | `6` |
| 7 | `context_switches` | `context-switches` | `7` |
| 8 | `cpu_migrations` | `cpu-migrations` | `8` |
| 9 | `ref_cycles` | `ref-cycles:u` | `9` |

Compute IPC only from the grouped `{cycles:u,instructions:u}` when both counts are present and cycles are nonzero. Ratios across other passes do not describe a single execution. Cache event definitions and reference cycle support depend on the PMU. Scheduler events describe their own pass, not interference during timing. Perf may silently restrict a scheduler event to user space and print a `:u` label with zero. That is not evidence of zero kernel scheduler events and is rejected.

## Availability and evidence

The prefix is `perf-<language>-<mode>`, with mode `counters` or `end-to-end`. `<prefix>.version` records `perf version` or its diagnostic. `<prefix>.status` records the probe exit code. If the probe fails or exceeds five seconds, all nine cells are `na` and no measurement is attempted.

For each attempted `<prefix>-<pass>`, inspect `.status` for the exit code, `.stat` for raw perf output, `.out` for driver stdout and `.log` for stderr. Early failures can leave some files empty or absent. `commands.log` records exact invocations and `diagnostics.log` includes setup errors. Each measurement has a 60-second timeout. Both timeouts allow two seconds before a forced kill. A nonzero status makes that pass unavailable, not other passes. Perf, control protocol and driver failures can all cause nonzero status, so inspect the logs before attributing a missing count to hardware.

Perf runs in the C locale with `--no-scale --no-big-num -x ';'`. The parser requires one exact event label, an unsigned 64-bit count, an empty unit, positive run time and a reported running percentage of 100. It ignores extra metric fields. A genuine measured zero stays `0`. Missing, unsupported, not-counted, malformed, duplicated or visibly multiplexed events yield `na` independently, including within the IPC group. The parser does not combine hybrid PMU labels or infer counts from scaled values. Multiplexing below perf's displayed precision cannot be ruled out.
