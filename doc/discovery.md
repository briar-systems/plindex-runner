# Local discovery

The CLI and website import the same mach module, `plindex_runner.index`. Pass a pinned checkout root and an arena to `index.load`. Keep the arena alive while reading the snapshot. No clone, network access, generated manifest or submission execution is part of discovery.

1. Read versioned contracts under `spec/`. The kernel directory and version identify the contract. `kernel.json` describes the task and correctness cases. `spec.md` is the human-readable definition.
2. Read each `impl/<language>/language.json` for language facts and the source extension. Walk that language's kernel and version directories. Derive the goal from the filename. Only accept sources belonging to a known contract.
3. Return the ordered snapshot or a diagnostic. Each implementation includes its repository-relative path and the original text. `index.find` requires a language, kernel, version and goal. A missing submission is not a substitute for another goal.

A dry run additionally requires the selected workload in that exact specification. The reader checks structure and the kind, unsigned inputs and exact results of v1 fixtures for `sum-u32`, `count-nonzero-u32` and `linear-search-zero-u32`. Other tasks need their own independent semantic checks. Discovery does not verify claims against external references or compare actual function outputs.
