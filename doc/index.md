# PLI measurement laboratory

The [public catalog](https://github.com/briar-systems/plindex) defines what to compute. This repository defines how to measure it. The website consumes immutable publications and must never need an active lab. Anyone should be able to inspect or independently reproduce a campaign without private services.

**Implemented boundary:** [discover a local tree](discovery.md), export [typed facts and source counts](facts.md), generate native workers for inspection, resolve a [plan v1](https://github.com/briar-systems/plindex/blob/main/doc/plan.md) selection and print a dry run. A successful plan is not approval to run. The [native lab](lab.md) compares C, Rust and mach in one of four execution contexts with [optional counters](counters.md). The separate [reviewed local workflow](local.md) builds C and Rust, checks a [common driver](u32.md) and records [paired statistics](analysis.md). [Score replay](scoring.md) calculates points and ranks from an explicit observation matrix. No clock changes, hardware qualification or publication.

**Design for later phases:**

1. [Freeze a campaign and qualify its machine](qualification.md).
2. [Build, verify and measure matched implementations](protocol.md).
3. [Publish the data behind every observation](publication.md).

First target: Linux x86_64 bare metal. Later add Linux on ARM, Windows and Darwin as distinct adapters with their own controls and qualification evidence. A portable runner build does not imply qualified measurement support.
