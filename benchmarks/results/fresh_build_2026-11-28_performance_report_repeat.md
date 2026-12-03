# ForgeCC Performance Report

> Historical result from 2026-11-28. This run predates allocation/copy parity
> and rotating implementation order. In addition, generated implementations
> perform per-call input shape and element-count checks that the handwritten
> baseline does not. These numbers are retained as an archived record, not as a
> fair current speedup comparison.

## Methodology

This report was generated from saved Phase 10.3 CSV measurements. Each workload
uses the same deterministic inputs for the straightforward C++ baseline, the
Graph IR implementation after the existing DCE/CSE passes, and the Loop IR
generated implementation, including tiled Loop IR variants for matmul. Warm-up
calls are excluded from timing; median kernel execution time is the primary
comparison metric. Compilation time is measured separately.

Input CSV: `benchmarks/results/fresh_build_2026-11-28_cpu_benchmarks_repeat.csv`

Configured warmup iterations: 5; measured iterations: 30. Raw per-iteration samples are retained in the CSV.

## Implementation comparison

Speedup is baseline median divided by compared median; values above 1.0 are faster.

| Workload | Dimensions | baseline median (ns) | optimized median (ns) | forgecc median (ns) | tiled-16 median (ns) | tiled-32 median (ns) | tiled-8 median (ns) |
|---|---:|---:|---:|---:|---:|---:|---:|
| add-1024 | [1024] | 14336.00 | 15478.50 | 12197.50 | unavailable | unavailable | unavailable |
| add-4096 | [4096] | 41723.00 | 40564.00 | 33062.00 | unavailable | unavailable | unavailable |
| matmul-128 | [128x128][128x128] | 10238950.50 | 10558659.00 | 23321708.50 | 15397224.50 | 14534481.50 | 16355595.50 |
| matmul-16 | [16x16][16x16] | 39524.50 | 38991.00 | 73105.00 | 46640.50 | 48343.00 | 53106.00 |
| matmul-1x3-3x1 | [1x3][3x1] | 56.50 | 202.00 | 213.00 | 227.00 | 230.00 | 233.50 |
| matmul-2x3-3x2 | [2x3][3x2] | 163.00 | 372.00 | 488.50 | 468.00 | 465.50 | 468.00 |
| matmul-32 | [32x32][32x32] | 277738.50 | 170856.00 | 346478.50 | 225743.00 | 217195.00 | 252994.00 |
| matmul-3x2-2x4 | [3x2][2x4] | 347.00 | 597.00 | 859.00 | 769.50 | 728.00 | 761.50 |
| matmul-4x3-3x5 | [4x3][3x5] | 600.00 | 805.00 | 1029.50 | 839.50 | 832.50 | 838.50 |
| matmul-64 | [64x64][64x64] | 1312217.00 | 1223860.50 | 2934932.00 | 1926028.00 | 1741746.50 | 2070568.50 |
| matmul-64x96-96x80 | [64x96][96x80] | 2559916.50 | 2667844.00 | 5793840.50 | 3871520.50 | 3654217.00 | 4096722.00 |
| matmul-8 | [8x8][8x8] | 4775.00 | 5144.00 | 10103.50 | 7482.00 | 7543.50 | 7487.00 |
| relu-1024 | [1024] | 11946.50 | 12501.50 | 10581.50 | unavailable | unavailable | unavailable |
| relu-4096 | [4096] | 51023.00 | 49950.00 | 42448.50 | unavailable | unavailable | unavailable |

| Workload | optimized difference vs baseline | forgecc difference vs baseline | tiled-16 difference vs baseline | tiled-32 difference vs baseline | tiled-8 difference vs baseline |
|---|---:|---:|---:|---:|---:|
| add-1024 | 7.97% | -14.92% | unavailable | unavailable | unavailable |
| add-4096 | -2.78% | -20.76% | unavailable | unavailable | unavailable |
| matmul-128 | 3.12% | 127.77% | 50.38% | 41.95% | 59.74% |
| matmul-16 | -1.35% | 84.96% | 18.00% | 22.31% | 34.36% |
| matmul-1x3-3x1 | 257.52% | 276.99% | 301.77% | 307.08% | 313.27% |
| matmul-2x3-3x2 | 128.22% | 199.69% | 187.12% | 185.58% | 187.12% |
| matmul-32 | -38.48% | 24.75% | -18.72% | -21.80% | -8.91% |
| matmul-3x2-2x4 | 72.05% | 147.55% | 121.76% | 109.80% | 119.45% |
| matmul-4x3-3x5 | 34.17% | 71.58% | 39.92% | 38.75% | 39.75% |
| matmul-64 | -6.73% | 123.66% | 46.78% | 32.73% | 57.79% |
| matmul-64x96-96x80 | 4.22% | 126.33% | 51.24% | 42.75% | 60.03% |
| matmul-8 | 7.73% | 111.59% | 56.69% | 57.98% | 56.80% |
| relu-1024 | 4.65% | -11.43% | unavailable | unavailable | unavailable |
| relu-4096 | -2.10% | -16.81% | unavailable | unavailable | unavailable |

## Relative speedups

Speedup is reference median divided by candidate median; values above 1.0 are faster.

| Workload | Implementation | Median (ns) | Vs baseline | Vs Loop IR |
|---|---|---:|---:|---:|
| add-1024 | optimized | 15478.50 | 0.926 | 0.788 |
| add-1024 | forgecc | 12197.50 | 1.175 | 1.000 |
| add-4096 | optimized | 40564.00 | 1.029 | 0.815 |
| add-4096 | forgecc | 33062.00 | 1.262 | 1.000 |
| matmul-128 | optimized | 10558659.00 | 0.970 | 2.209 |
| matmul-128 | forgecc | 23321708.50 | 0.439 | 1.000 |
| matmul-128 | tiled-16 | 15397224.50 | 0.665 | 1.515 |
| matmul-128 | tiled-32 | 14534481.50 | 0.704 | 1.605 |
| matmul-128 | tiled-8 | 16355595.50 | 0.626 | 1.426 |
| matmul-16 | optimized | 38991.00 | 1.014 | 1.875 |
| matmul-16 | forgecc | 73105.00 | 0.541 | 1.000 |
| matmul-16 | tiled-16 | 46640.50 | 0.847 | 1.567 |
| matmul-16 | tiled-32 | 48343.00 | 0.818 | 1.512 |
| matmul-16 | tiled-8 | 53106.00 | 0.744 | 1.377 |
| matmul-1x3-3x1 | optimized | 202.00 | 0.280 | 1.054 |
| matmul-1x3-3x1 | forgecc | 213.00 | 0.265 | 1.000 |
| matmul-1x3-3x1 | tiled-16 | 227.00 | 0.249 | 0.938 |
| matmul-1x3-3x1 | tiled-32 | 230.00 | 0.246 | 0.926 |
| matmul-1x3-3x1 | tiled-8 | 233.50 | 0.242 | 0.912 |
| matmul-2x3-3x2 | optimized | 372.00 | 0.438 | 1.313 |
| matmul-2x3-3x2 | forgecc | 488.50 | 0.334 | 1.000 |
| matmul-2x3-3x2 | tiled-16 | 468.00 | 0.348 | 1.044 |
| matmul-2x3-3x2 | tiled-32 | 465.50 | 0.350 | 1.049 |
| matmul-2x3-3x2 | tiled-8 | 468.00 | 0.348 | 1.044 |
| matmul-32 | optimized | 170856.00 | 1.626 | 2.028 |
| matmul-32 | forgecc | 346478.50 | 0.802 | 1.000 |
| matmul-32 | tiled-16 | 225743.00 | 1.230 | 1.535 |
| matmul-32 | tiled-32 | 217195.00 | 1.279 | 1.595 |
| matmul-32 | tiled-8 | 252994.00 | 1.098 | 1.370 |
| matmul-3x2-2x4 | optimized | 597.00 | 0.581 | 1.439 |
| matmul-3x2-2x4 | forgecc | 859.00 | 0.404 | 1.000 |
| matmul-3x2-2x4 | tiled-16 | 769.50 | 0.451 | 1.116 |
| matmul-3x2-2x4 | tiled-32 | 728.00 | 0.477 | 1.180 |
| matmul-3x2-2x4 | tiled-8 | 761.50 | 0.456 | 1.128 |
| matmul-4x3-3x5 | optimized | 805.00 | 0.745 | 1.279 |
| matmul-4x3-3x5 | forgecc | 1029.50 | 0.583 | 1.000 |
| matmul-4x3-3x5 | tiled-16 | 839.50 | 0.715 | 1.226 |
| matmul-4x3-3x5 | tiled-32 | 832.50 | 0.721 | 1.237 |
| matmul-4x3-3x5 | tiled-8 | 838.50 | 0.716 | 1.228 |
| matmul-64 | optimized | 1223860.50 | 1.072 | 2.398 |
| matmul-64 | forgecc | 2934932.00 | 0.447 | 1.000 |
| matmul-64 | tiled-16 | 1926028.00 | 0.681 | 1.524 |
| matmul-64 | tiled-32 | 1741746.50 | 0.753 | 1.685 |
| matmul-64 | tiled-8 | 2070568.50 | 0.634 | 1.417 |
| matmul-64x96-96x80 | optimized | 2667844.00 | 0.960 | 2.172 |
| matmul-64x96-96x80 | forgecc | 5793840.50 | 0.442 | 1.000 |
| matmul-64x96-96x80 | tiled-16 | 3871520.50 | 0.661 | 1.497 |
| matmul-64x96-96x80 | tiled-32 | 3654217.00 | 0.701 | 1.586 |
| matmul-64x96-96x80 | tiled-8 | 4096722.00 | 0.625 | 1.414 |
| matmul-8 | optimized | 5144.00 | 0.928 | 1.964 |
| matmul-8 | forgecc | 10103.50 | 0.473 | 1.000 |
| matmul-8 | tiled-16 | 7482.00 | 0.638 | 1.350 |
| matmul-8 | tiled-32 | 7543.50 | 0.633 | 1.339 |
| matmul-8 | tiled-8 | 7487.00 | 0.638 | 1.349 |
| relu-1024 | optimized | 12501.50 | 0.956 | 0.846 |
| relu-1024 | forgecc | 10581.50 | 1.129 | 1.000 |
| relu-4096 | optimized | 49950.00 | 1.021 | 0.850 |
| relu-4096 | forgecc | 42448.50 | 1.202 | 1.000 |

## Best implementation summary

Speedup is reference median divided by candidate median; values above 1.0 are faster.
The `forgecc` column is the baseline Loop IR implementation; tiled columns apply to matmul workloads.

| Workload | Baseline median (ns) | Loop IR median (ns) | Best implementation | Best tiled variant | Best vs baseline | Best vs Loop IR |
|---|---:|---:|---|---|---:|---:|
| add-1024 | 14336.00 | 12197.50 | forgecc | n/a | 1.175 | 1.000 |
| add-4096 | 41723.00 | 33062.00 | forgecc | n/a | 1.262 | 1.000 |
| matmul-128 | 10238950.50 | 23321708.50 | baseline | tiled-32 | 1.000 | 2.278 |
| matmul-16 | 39524.50 | 73105.00 | optimized | tiled-16 | 1.014 | 1.875 |
| matmul-1x3-3x1 | 56.50 | 213.00 | baseline | tiled-16 | 1.000 | 3.770 |
| matmul-2x3-3x2 | 163.00 | 488.50 | baseline | tiled-32 | 1.000 | 2.997 |
| matmul-32 | 277738.50 | 346478.50 | optimized | tiled-32 | 1.626 | 2.028 |
| matmul-3x2-2x4 | 347.00 | 859.00 | baseline | tiled-32 | 1.000 | 2.476 |
| matmul-4x3-3x5 | 600.00 | 1029.50 | baseline | tiled-32 | 1.000 | 1.716 |
| matmul-64 | 1312217.00 | 2934932.00 | optimized | tiled-32 | 1.072 | 2.398 |
| matmul-64x96-96x80 | 2559916.50 | 5793840.50 | baseline | tiled-32 | 1.000 | 2.263 |
| matmul-8 | 4775.00 | 10103.50 | baseline | tiled-16 | 1.000 | 2.116 |
| relu-1024 | 11946.50 | 10581.50 | forgecc | n/a | 1.129 | 1.000 |
| relu-4096 | 51023.00 | 42448.50 | forgecc | n/a | 1.202 | 1.000 |

Across 10 matmul workloads, the best tested tiled variant was not faster than the baseline Loop IR for 9 workload(s). This is a measured observation for this run, not a universal tile-size recommendation.

## Scaling observations

The work-unit column is an observed normalization only; it is not a complexity proof.

| Workload | Implementation | Dimensions | Work units | Median (ns) | ns/work unit |
|---|---|---|---:|---:|---:|
| add-1024 | baseline | [1024] | 1024 | 14336.00 | 14.00 |
| add-1024 | optimized | [1024] | 1024 | 15478.50 | 15.12 |
| add-1024 | forgecc | [1024] | 1024 | 12197.50 | 11.91 |
| add-4096 | baseline | [4096] | 4096 | 41723.00 | 10.19 |
| add-4096 | optimized | [4096] | 4096 | 40564.00 | 9.90 |
| add-4096 | forgecc | [4096] | 4096 | 33062.00 | 8.07 |
| matmul-128 | baseline | [128x128][128x128] | 2097152 | 10238950.50 | 4.88 |
| matmul-128 | optimized | [128x128][128x128] | 2097152 | 10558659.00 | 5.03 |
| matmul-128 | forgecc | [128x128][128x128] | 2097152 | 23321708.50 | 11.12 |
| matmul-128 | tiled-16 | [128x128][128x128] | 2097152 | 15397224.50 | 7.34 |
| matmul-128 | tiled-32 | [128x128][128x128] | 2097152 | 14534481.50 | 6.93 |
| matmul-128 | tiled-8 | [128x128][128x128] | 2097152 | 16355595.50 | 7.80 |
| matmul-16 | baseline | [16x16][16x16] | 4096 | 39524.50 | 9.65 |
| matmul-16 | optimized | [16x16][16x16] | 4096 | 38991.00 | 9.52 |
| matmul-16 | forgecc | [16x16][16x16] | 4096 | 73105.00 | 17.85 |
| matmul-16 | tiled-16 | [16x16][16x16] | 4096 | 46640.50 | 11.39 |
| matmul-16 | tiled-32 | [16x16][16x16] | 4096 | 48343.00 | 11.80 |
| matmul-16 | tiled-8 | [16x16][16x16] | 4096 | 53106.00 | 12.97 |
| matmul-1x3-3x1 | baseline | [1x3][3x1] | 3 | 56.50 | 18.83 |
| matmul-1x3-3x1 | optimized | [1x3][3x1] | 3 | 202.00 | 67.33 |
| matmul-1x3-3x1 | forgecc | [1x3][3x1] | 3 | 213.00 | 71.00 |
| matmul-1x3-3x1 | tiled-16 | [1x3][3x1] | 3 | 227.00 | 75.67 |
| matmul-1x3-3x1 | tiled-32 | [1x3][3x1] | 3 | 230.00 | 76.67 |
| matmul-1x3-3x1 | tiled-8 | [1x3][3x1] | 3 | 233.50 | 77.83 |
| matmul-2x3-3x2 | baseline | [2x3][3x2] | 12 | 163.00 | 13.58 |
| matmul-2x3-3x2 | optimized | [2x3][3x2] | 12 | 372.00 | 31.00 |
| matmul-2x3-3x2 | forgecc | [2x3][3x2] | 12 | 488.50 | 40.71 |
| matmul-2x3-3x2 | tiled-16 | [2x3][3x2] | 12 | 468.00 | 39.00 |
| matmul-2x3-3x2 | tiled-32 | [2x3][3x2] | 12 | 465.50 | 38.79 |
| matmul-2x3-3x2 | tiled-8 | [2x3][3x2] | 12 | 468.00 | 39.00 |
| matmul-32 | baseline | [32x32][32x32] | 32768 | 277738.50 | 8.48 |
| matmul-32 | optimized | [32x32][32x32] | 32768 | 170856.00 | 5.21 |
| matmul-32 | forgecc | [32x32][32x32] | 32768 | 346478.50 | 10.57 |
| matmul-32 | tiled-16 | [32x32][32x32] | 32768 | 225743.00 | 6.89 |
| matmul-32 | tiled-32 | [32x32][32x32] | 32768 | 217195.00 | 6.63 |
| matmul-32 | tiled-8 | [32x32][32x32] | 32768 | 252994.00 | 7.72 |
| matmul-3x2-2x4 | baseline | [3x2][2x4] | 24 | 347.00 | 14.46 |
| matmul-3x2-2x4 | optimized | [3x2][2x4] | 24 | 597.00 | 24.88 |
| matmul-3x2-2x4 | forgecc | [3x2][2x4] | 24 | 859.00 | 35.79 |
| matmul-3x2-2x4 | tiled-16 | [3x2][2x4] | 24 | 769.50 | 32.06 |
| matmul-3x2-2x4 | tiled-32 | [3x2][2x4] | 24 | 728.00 | 30.33 |
| matmul-3x2-2x4 | tiled-8 | [3x2][2x4] | 24 | 761.50 | 31.73 |
| matmul-4x3-3x5 | baseline | [4x3][3x5] | 60 | 600.00 | 10.00 |
| matmul-4x3-3x5 | optimized | [4x3][3x5] | 60 | 805.00 | 13.42 |
| matmul-4x3-3x5 | forgecc | [4x3][3x5] | 60 | 1029.50 | 17.16 |
| matmul-4x3-3x5 | tiled-16 | [4x3][3x5] | 60 | 839.50 | 13.99 |
| matmul-4x3-3x5 | tiled-32 | [4x3][3x5] | 60 | 832.50 | 13.88 |
| matmul-4x3-3x5 | tiled-8 | [4x3][3x5] | 60 | 838.50 | 13.97 |
| matmul-64 | baseline | [64x64][64x64] | 262144 | 1312217.00 | 5.01 |
| matmul-64 | optimized | [64x64][64x64] | 262144 | 1223860.50 | 4.67 |
| matmul-64 | forgecc | [64x64][64x64] | 262144 | 2934932.00 | 11.20 |
| matmul-64 | tiled-16 | [64x64][64x64] | 262144 | 1926028.00 | 7.35 |
| matmul-64 | tiled-32 | [64x64][64x64] | 262144 | 1741746.50 | 6.64 |
| matmul-64 | tiled-8 | [64x64][64x64] | 262144 | 2070568.50 | 7.90 |
| matmul-64x96-96x80 | baseline | [64x96][96x80] | 491520 | 2559916.50 | 5.21 |
| matmul-64x96-96x80 | optimized | [64x96][96x80] | 491520 | 2667844.00 | 5.43 |
| matmul-64x96-96x80 | forgecc | [64x96][96x80] | 491520 | 5793840.50 | 11.79 |
| matmul-64x96-96x80 | tiled-16 | [64x96][96x80] | 491520 | 3871520.50 | 7.88 |
| matmul-64x96-96x80 | tiled-32 | [64x96][96x80] | 491520 | 3654217.00 | 7.43 |
| matmul-64x96-96x80 | tiled-8 | [64x96][96x80] | 491520 | 4096722.00 | 8.33 |
| matmul-8 | baseline | [8x8][8x8] | 512 | 4775.00 | 9.33 |
| matmul-8 | optimized | [8x8][8x8] | 512 | 5144.00 | 10.05 |
| matmul-8 | forgecc | [8x8][8x8] | 512 | 10103.50 | 19.73 |
| matmul-8 | tiled-16 | [8x8][8x8] | 512 | 7482.00 | 14.61 |
| matmul-8 | tiled-32 | [8x8][8x8] | 512 | 7543.50 | 14.73 |
| matmul-8 | tiled-8 | [8x8][8x8] | 512 | 7487.00 | 14.62 |
| relu-1024 | baseline | [1024] | 1024 | 11946.50 | 11.67 |
| relu-1024 | optimized | [1024] | 1024 | 12501.50 | 12.21 |
| relu-1024 | forgecc | [1024] | 1024 | 10581.50 | 10.33 |
| relu-4096 | baseline | [4096] | 4096 | 51023.00 | 12.46 |
| relu-4096 | optimized | [4096] | 4096 | 49950.00 | 12.19 |
| relu-4096 | forgecc | [4096] | 4096 | 42448.50 | 10.36 |

Measured observations should be compared across rows with the same implementation and
workload family; machine noise, allocation behavior, and compiler output can affect
individual measurements.

## Compilation and artifacts

These values are separate from steady-state execution timing.

| Workload | Compilation (ms) | Generated source (bytes) | Executable (bytes) |
|---|---:|---:|---:|
| add-1024 | 746.440 | 6006 | 53960 |
| add-4096 | 749.487 | 6006 | 53960 |
| matmul-128 | 790.824 | 17382 | 67576 |
| matmul-16 | 803.647 | 17254 | 67576 |
| matmul-1x3-3x1 | 821.581 | 17110 | 67576 |
| matmul-2x3-3x2 | 801.827 | 17126 | 67576 |
| matmul-32 | 763.948 | 17272 | 67576 |
| matmul-3x2-2x4 | 760.185 | 17132 | 67576 |
| matmul-4x3-3x5 | 768.920 | 17144 | 67576 |
| matmul-64 | 850.416 | 17272 | 67576 |
| matmul-64x96-96x80 | 854.543 | 17272 | 67576 |
| matmul-8 | 747.919 | 17144 | 67576 |
| relu-1024 | 769.657 | 4958 | 53952 |
| relu-4096 | 813.358 | 4958 | 53952 |

## Limitations

- Compilation time is measured separately and is not included in kernel timings.
- The benchmark consumes output through a checksum; this report does not replace
  the element-by-element correctness tests.
- Results are CPU- and system-dependent, and small workloads are sensitive to
  scheduling and timer resolution.
- The timed generated `compute` calls validate each input's shape and element
  count; the handwritten baseline does not. Timed work is therefore asymmetric.
- The CSV does not record host, operating system, or compiler-version metadata.
- Hardware counters are not collected automatically. If Linux `perf` is available,
  it can be used separately, for example: `perf stat -e cycles,instructions,cache-misses
  ./build/benchmarks/forgecc_benchmarks ...`. Counter availability depends on
  kernel permissions and the host CPU.

## Cache and locality interpretation

The baseline accesses `B[k, j]` with a row stride as the reduction index changes.
The tiled implementation reuses smaller row, column, and shared-dimension blocks,
and its innermost column loop accesses rows of `B` and `C` contiguously. This is
expected to improve spatial and temporal locality when a tile fits useful cache
levels, but this report contains timing measurements only. It does not measure L1,
L2, or L3 cache events.

## Conclusions

The tables above report measured differences only. Small workloads may remain faster
with the baseline because tiled-loop and boundary overhead dominates. Larger
workloads may benefit from cache blocking, but the best tile size is workload- and
machine-dependent. Additional repeated runs and hardware counters are needed to
separate locality effects from system noise. Because input validation is timed
only for generated implementations, the ratios above are not an equal-work
comparison and should not be presented as fair speedups.
