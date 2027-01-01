# Replay a scorecard

`plindex_runner score <matrix.tsv>` implements [PLI scoring edition 1](https://github.com/briar-systems/plindex/blob/main/doc/scoring.md). It reads one set of matched observations. It does not invoke a compiler, run a benchmark, validate a campaign or publish a ranking. **CALCULATION ONLY** applies to every output row. A lab export is not a score matrix.

## Worked example

These are synthetic inputs, not measured results. The reference for each cost is 100 in its own unit. Save this tab-separated text as `out/score-demo.tsv`:

```tsv
balanced-v1	illustration	alpha	beta	gamma
build	app	lower	100	100	100	100
memory	peak	lower	100	200	100	na
portability	targets	coverage	4	3	2	0
runtime	batch	lower	100	50	100	100
```

Run `mach run . -- score out/score-demo.tsv`. The report includes every cell, then each dimension's mean and finally the overall score. A dash in the task column denotes an aggregate. Here are the aggregate rows transposed for readability:

| Candidate | Runtime | Build | Memory | Portability | Overall | Overall rank |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| alpha | 666.667 | 500.000 | 333.333 | 750.000 | 541.667 | 1 |
| beta | 500.000 | 500.000 | 500.000 | 500.000 | 500.000 | 2 |
| gamma | 500.000 | 500.000 | na | 0.000 | na | na |

All three tie for first on build time. Gamma has a measured zero for portability and no measurement for memory. It keeps its joint second place on runtime but cannot receive an overall rank.

## Matrix contract

- Use UTF-8, tabs, LF, no empty fields, no quotes and an optional final LF. IDs match `[a-z][a-z0-9-]{0,63}`. Sort by byte order. All quantities are unsigned decimal integers through `18446744073709551615` or `na` for a missing observation.
- The header is `balanced-v1`, one scope ID and 1 to 64 distinct language IDs in ascending order. A scope identifies one frozen comparison, not one language. No row may override it or select different anchors for individual languages.
- Each of 1 to 256 rows declares a dimension ID, task ID, rule, positive reference and exactly one observation per language. Order rows by dimension, then task. Duplicate pairs are invalid. The dimension names `overall` and `balanced-v1` are reserved.
- `lower` and `higher` compare the observation to its anchor. `coverage` divides passed by required and rejects values above the required count. `portability` requires coverage. Use separate dimension IDs for distinct syntax measurements or other independent metrics.
- `runtime` (batch ns), `build` (clean build ns) and `memory` (peak resident bytes) require `lower` and positive observations. Only these dimensions contribute to `balanced-v1`, with weights 50%, 25% and 25%. An absent dimension or `na` in any of its required cells prevents a dependent score. Other scores remain available.
- Compute millipoints with integer arithmetic, rounding half up at each step. Average the rounded cells once per dimension. Rank by counted strictly higher scores, never by row order or unrounded values. Invalid input produces a diagnostic instead of a partial report.

## Trust boundary

The input defines the required rows for this calculation. A scope ID alone cannot prove that the producer included all preregistered tasks or used the correct inputs, units and toolchains. Before publication, independently match the matrix to the frozen manifest, verify the underlying evidence and qualification, and retain the reasons for every missing value. Publish uncertainty and the input matrix with the report. An ordinal difference alone does not establish a performance difference.
