# Local discovery

The CLI and website import the same mach module, `plindex_runner.index`. Pass a pinned checkout root and an arena to `index.load`. Keep the arena alive while reading the snapshot. No clone, network access, generated manifest or submission execution is part of discovery.

1. Read versioned contracts under `spec/`. The kernel directory and version identify the contract. `kernel.json` describes the task and correctness cases. `spec.md` is the human-readable definition.
2. Read each `impl/<language>/language.json` for language facts and the source extension. Walk that language's kernel and version directories. Derive the goal from the filename. Only accept sources belonging to a known contract.
3. Return the ordered snapshot or a diagnostic. Each implementation includes its repository-relative path and the original text. `index.find` requires a language, kernel, version and goal. A missing submission is not a substitute for another goal.

A dry run additionally requires the selected workload in that exact specification. The reader checks structure and the kind, unsigned inputs and exact results of v1 fixtures for `sum-u32`, `count-nonzero-u32` and `linear-search-zero-u32`. For `filter-nonzero-u8` v1 it checks the exact retained byte sequence, including order and duplicates. Other tasks still need independent semantic checks. Discovery does not fetch evidence or compare actual function outputs.

Schema 2 profiles carry [typed facts](facts.md). Schema 2 specifications require a logical `signature` with `input`, `output`, `result`, `capacity` and `reset`. The two accepted shapes are read-only u32 to u64 with no output buffer, and read-only u8 to u64 with a separate input-length u8 output zeroed before each batch. A known task must match its oracle. Only reviewed task IDs resolve to native entry points. Schema 1 remains readable without inventing facts or permitting the new byte task without its signature.
