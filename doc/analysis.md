# Reading an unqualified local run

`analysis.report` describes one local run, not a ranking or a [qualified campaign](qualification.md). It uses only the supplied observations. It does not measure, filter or reorder the raw data.

Pass exactly 12 rounds from the same workload and run. Each `Pair` holds the C and Rust **batch totals** in nanoseconds for one round. Both batches in every round must have the same positive `calls` count. The caller must preserve the pairing and check the schedule (six C-first and six Rust-first). Times alone cannot establish order or balance. Missing pairs, a different round count, nonpositive times or a nonpositive call count invalidate the whole report.

## Reproducing the summary

1. For round `i`, compute `c_ns[i] / calls` and `rust_ns[i] / calls` in ns/call. One round contributes one observation per implementation, not `calls` independent observations.
2. Before sorting, compute `rust_ns[i] / c_ns[i]` for each pair. The call count cancels. The reported effect is the **median of these ratios**, not the ratio of the two time medians. A ratio of 1 means equal elapsed time. Above 1 means more Rust time and below 1 means less.
3. Sort each of the three series independently. For sorted values `x1` through `x12`, the median is `(x6 + x7) / 2`. The middle half runs from `Q1 = (x3 + x4) / 2` to `Q3 = (x9 + x10) / 2`, the medians of the lower and upper halves. The minimum and maximum show the full observed range. Calculations use binary64 and only the display rounds to six significant digits.

## Sensitivity, not confidence

The last line shows how much the median ratio can change if any one pair is omitted. Among the sorted ratios, dropping one of the lower six leaves `x7` in the middle of eleven. Dropping one of the upper six leaves `x6`. So the exact range of those twelve medians is `[x6, x7]`. The main summary still includes every pair.

This checks sensitivity to a single round, not repeatability across runs. Even a zero-width range cannot rule out shared process effects, order effects or host drift. These observations do not establish independent replications, a confidence level, significance or practical equivalence.
