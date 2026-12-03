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

Input CSV: `benchmarks/results/fresh_build_2026-11-28_cpu_benchmarks.csv`

Configured warmup iterations: 5; measured iterations: 30. Raw per-iteration samples are retained in the CSV.

## Implementation comparison

Speedup is baseline median divided by compared median; values above 1.0 are faster.

| Workload | Dimensions | baseline median (ns) | optimized median (ns) | forgecc median (ns) | tiled-16 median (ns) | tiled-32 median (ns) | tiled-8 median (ns) |
|---|---:|---:|---:|---:|---:|---:|---:|
| add-1024 | [1024] | 17210.00 | 16520.00 | 12793.00 | unavailable | unavailable | unavailable |
| add-4096 | [4096] | 60142.50 | 72149.00 | 55149.00 | unavailable | unavailable | unavailable |
| matmul-128 | [128x128][128x128] | 15902873.50 | 16454605.50 | 35618351.00 | 24727619.50 | 22637780.00 | 25526661.00 |
| matmul-16 | [16x16][16x16] | 56148.50 | 54040.50 | 80300.50 | 51376.00 | 49989.00 | 54446.00 |
| matmul-1x3-3x1 | [1x3][3x1] | 108.00 | 362.50 | 400.00 | 466.00 | 454.00 | 466.50 |
| matmul-2x3-3x2 | [2x3][3x2] | 169.00 | 415.00 | 513.50 | 518.50 | 502.00 | 496.00 |
| matmul-32 | [32x32][32x32] | 262040.00 | 265190.50 | 588234.50 | 373529.50 | 334760.50 | 611702.50 |
| matmul-3x2-2x4 | [3x2][2x4] | 471.50 | 729.50 | 1053.00 | 919.00 | 922.00 | 905.00 |
| matmul-4x3-3x5 | [4x3][3x5] | 863.50 | 1249.50 | 1599.00 | 1264.00 | 1293.50 | 1273.50 |
| matmul-64 | [64x64][64x64] | 1899924.50 | 1900160.00 | 4304580.50 | 2864647.00 | 2661805.00 | 3093836.00 |
| matmul-64x96-96x80 | [64x96][96x80] | 4671828.00 | 4559460.50 | 10783822.00 | 6367927.00 | 6046539.50 | 7019772.00 |
| matmul-8 | [8x8][8x8] | 6167.00 | 7009.00 | 23073.00 | 10134.00 | 9765.50 | 10074.50 |
| relu-1024 | [1024] | 13348.50 | 13488.00 | 11281.50 | unavailable | unavailable | unavailable |
| relu-4096 | [4096] | 53049.50 | 61328.00 | 71936.50 | unavailable | unavailable | unavailable |

| Workload | optimized difference vs baseline | forgecc difference vs baseline | tiled-16 difference vs baseline | tiled-32 difference vs baseline | tiled-8 difference vs baseline |
|---|---:|---:|---:|---:|---:|
| add-1024 | -4.01% | -25.67% | unavailable | unavailable | unavailable |
| add-4096 | 19.96% | -8.30% | unavailable | unavailable | unavailable |
| matmul-128 | 3.47% | 123.97% | 55.49% | 42.35% | 60.52% |
| matmul-16 | -3.75% | 43.01% | -8.50% | -10.97% | -3.03% |
| matmul-1x3-3x1 | 235.65% | 270.37% | 331.48% | 320.37% | 331.94% |
| matmul-2x3-3x2 | 145.56% | 203.85% | 206.80% | 197.04% | 193.49% |
| matmul-32 | 1.20% | 124.48% | 42.55% | 27.75% | 133.44% |
| matmul-3x2-2x4 | 54.72% | 123.33% | 94.91% | 95.55% | 91.94% |
| matmul-4x3-3x5 | 44.70% | 85.18% | 46.38% | 49.80% | 47.48% |
| matmul-64 | 0.01% | 126.57% | 50.78% | 40.10% | 62.84% |
| matmul-64x96-96x80 | -2.41% | 130.83% | 36.30% | 29.43% | 50.26% |
| matmul-8 | 13.65% | 274.14% | 64.33% | 58.35% | 63.36% |
| relu-1024 | 1.05% | -15.48% | unavailable | unavailable | unavailable |
| relu-4096 | 15.61% | 35.60% | unavailable | unavailable | unavailable |

## Relative speedups

Speedup is reference median divided by candidate median; values above 1.0 are faster.

| Workload | Implementation | Median (ns) | Vs baseline | Vs Loop IR |
|---|---|---:|---:|---:|
| add-1024 | optimized | 16520.00 | 1.042 | 0.774 |
| add-1024 | forgecc | 12793.00 | 1.345 | 1.000 |
| add-4096 | optimized | 72149.00 | 0.834 | 0.764 |
| add-4096 | forgecc | 55149.00 | 1.091 | 1.000 |
| matmul-128 | optimized | 16454605.50 | 0.966 | 2.165 |
| matmul-128 | forgecc | 35618351.00 | 0.446 | 1.000 |
| matmul-128 | tiled-16 | 24727619.50 | 0.643 | 1.440 |
| matmul-128 | tiled-32 | 22637780.00 | 0.702 | 1.573 |
| matmul-128 | tiled-8 | 25526661.00 | 0.623 | 1.395 |
| matmul-16 | optimized | 54040.50 | 1.039 | 1.486 |
| matmul-16 | forgecc | 80300.50 | 0.699 | 1.000 |
| matmul-16 | tiled-16 | 51376.00 | 1.093 | 1.563 |
| matmul-16 | tiled-32 | 49989.00 | 1.123 | 1.606 |
| matmul-16 | tiled-8 | 54446.00 | 1.031 | 1.475 |
| matmul-1x3-3x1 | optimized | 362.50 | 0.298 | 1.103 |
| matmul-1x3-3x1 | forgecc | 400.00 | 0.270 | 1.000 |
| matmul-1x3-3x1 | tiled-16 | 466.00 | 0.232 | 0.858 |
| matmul-1x3-3x1 | tiled-32 | 454.00 | 0.238 | 0.881 |
| matmul-1x3-3x1 | tiled-8 | 466.50 | 0.232 | 0.857 |
| matmul-2x3-3x2 | optimized | 415.00 | 0.407 | 1.237 |
| matmul-2x3-3x2 | forgecc | 513.50 | 0.329 | 1.000 |
| matmul-2x3-3x2 | tiled-16 | 518.50 | 0.326 | 0.990 |
| matmul-2x3-3x2 | tiled-32 | 502.00 | 0.337 | 1.023 |
| matmul-2x3-3x2 | tiled-8 | 496.00 | 0.341 | 1.035 |
| matmul-32 | optimized | 265190.50 | 0.988 | 2.218 |
| matmul-32 | forgecc | 588234.50 | 0.445 | 1.000 |
| matmul-32 | tiled-16 | 373529.50 | 0.702 | 1.575 |
| matmul-32 | tiled-32 | 334760.50 | 0.783 | 1.757 |
| matmul-32 | tiled-8 | 611702.50 | 0.428 | 0.962 |
| matmul-3x2-2x4 | optimized | 729.50 | 0.646 | 1.443 |
| matmul-3x2-2x4 | forgecc | 1053.00 | 0.448 | 1.000 |
| matmul-3x2-2x4 | tiled-16 | 919.00 | 0.513 | 1.146 |
| matmul-3x2-2x4 | tiled-32 | 922.00 | 0.511 | 1.142 |
| matmul-3x2-2x4 | tiled-8 | 905.00 | 0.521 | 1.164 |
| matmul-4x3-3x5 | optimized | 1249.50 | 0.691 | 1.280 |
| matmul-4x3-3x5 | forgecc | 1599.00 | 0.540 | 1.000 |
| matmul-4x3-3x5 | tiled-16 | 1264.00 | 0.683 | 1.265 |
| matmul-4x3-3x5 | tiled-32 | 1293.50 | 0.668 | 1.236 |
| matmul-4x3-3x5 | tiled-8 | 1273.50 | 0.678 | 1.256 |
| matmul-64 | optimized | 1900160.00 | 1.000 | 2.265 |
| matmul-64 | forgecc | 4304580.50 | 0.441 | 1.000 |
| matmul-64 | tiled-16 | 2864647.00 | 0.663 | 1.503 |
| matmul-64 | tiled-32 | 2661805.00 | 0.714 | 1.617 |
| matmul-64 | tiled-8 | 3093836.00 | 0.614 | 1.391 |
| matmul-64x96-96x80 | optimized | 4559460.50 | 1.025 | 2.365 |
| matmul-64x96-96x80 | forgecc | 10783822.00 | 0.433 | 1.000 |
| matmul-64x96-96x80 | tiled-16 | 6367927.00 | 0.734 | 1.693 |
| matmul-64x96-96x80 | tiled-32 | 6046539.50 | 0.773 | 1.783 |
| matmul-64x96-96x80 | tiled-8 | 7019772.00 | 0.666 | 1.536 |
| matmul-8 | optimized | 7009.00 | 0.880 | 3.292 |
| matmul-8 | forgecc | 23073.00 | 0.267 | 1.000 |
| matmul-8 | tiled-16 | 10134.00 | 0.609 | 2.277 |
| matmul-8 | tiled-32 | 9765.50 | 0.632 | 2.363 |
| matmul-8 | tiled-8 | 10074.50 | 0.612 | 2.290 |
| relu-1024 | optimized | 13488.00 | 0.990 | 0.836 |
| relu-1024 | forgecc | 11281.50 | 1.183 | 1.000 |
| relu-4096 | optimized | 61328.00 | 0.865 | 1.173 |
| relu-4096 | forgecc | 71936.50 | 0.737 | 1.000 |

## Best implementation summary

Speedup is reference median divided by candidate median; values above 1.0 are faster.
The `forgecc` column is the baseline Loop IR implementation; tiled columns apply to matmul workloads.

| Workload | Baseline median (ns) | Loop IR median (ns) | Best implementation | Best tiled variant | Best vs baseline | Best vs Loop IR |
|---|---:|---:|---|---|---:|---:|
| add-1024 | 17210.00 | 12793.00 | forgecc | n/a | 1.345 | 1.000 |
| add-4096 | 60142.50 | 55149.00 | forgecc | n/a | 1.091 | 1.000 |
| matmul-128 | 15902873.50 | 35618351.00 | baseline | tiled-32 | 1.000 | 2.240 |
| matmul-16 | 56148.50 | 80300.50 | tiled-32 | tiled-32 | 1.123 | 1.606 |
| matmul-1x3-3x1 | 108.00 | 400.00 | baseline | tiled-32 | 1.000 | 3.704 |
| matmul-2x3-3x2 | 169.00 | 513.50 | baseline | tiled-8 | 1.000 | 3.038 |
| matmul-32 | 262040.00 | 588234.50 | baseline | tiled-32 | 1.000 | 2.245 |
| matmul-3x2-2x4 | 471.50 | 1053.00 | baseline | tiled-8 | 1.000 | 2.233 |
| matmul-4x3-3x5 | 863.50 | 1599.00 | baseline | tiled-16 | 1.000 | 1.852 |
| matmul-64 | 1899924.50 | 4304580.50 | baseline | tiled-32 | 1.000 | 2.266 |
| matmul-64x96-96x80 | 4671828.00 | 10783822.00 | optimized | tiled-32 | 1.025 | 2.365 |
| matmul-8 | 6167.00 | 23073.00 | baseline | tiled-32 | 1.000 | 3.741 |
| relu-1024 | 13348.50 | 11281.50 | forgecc | n/a | 1.183 | 1.000 |
| relu-4096 | 53049.50 | 71936.50 | baseline | n/a | 1.000 | 1.356 |

Across 10 matmul workloads, the best tested tiled variant was not faster than the baseline Loop IR for 9 workload(s). This is a measured observation for this run, not a universal tile-size recommendation.

## Scaling observations

The work-unit column is an observed normalization only; it is not a complexity proof.

| Workload | Implementation | Dimensions | Work units | Median (ns) | ns/work unit |
|---|---|---|---:|---:|---:|
| add-1024 | baseline | [1024] | 1024 | 17210.00 | 16.81 |
| add-1024 | optimized | [1024] | 1024 | 16520.00 | 16.13 |
| add-1024 | forgecc | [1024] | 1024 | 12793.00 | 12.49 |
| add-4096 | baseline | [4096] | 4096 | 60142.50 | 14.68 |
| add-4096 | optimized | [4096] | 4096 | 72149.00 | 17.61 |
| add-4096 | forgecc | [4096] | 4096 | 55149.00 | 13.46 |
| matmul-128 | baseline | [128x128][128x128] | 2097152 | 15902873.50 | 7.58 |
| matmul-128 | optimized | [128x128][128x128] | 2097152 | 16454605.50 | 7.85 |
| matmul-128 | forgecc | [128x128][128x128] | 2097152 | 35618351.00 | 16.98 |
| matmul-128 | tiled-16 | [128x128][128x128] | 2097152 | 24727619.50 | 11.79 |
| matmul-128 | tiled-32 | [128x128][128x128] | 2097152 | 22637780.00 | 10.79 |
| matmul-128 | tiled-8 | [128x128][128x128] | 2097152 | 25526661.00 | 12.17 |
| matmul-16 | baseline | [16x16][16x16] | 4096 | 56148.50 | 13.71 |
| matmul-16 | optimized | [16x16][16x16] | 4096 | 54040.50 | 13.19 |
| matmul-16 | forgecc | [16x16][16x16] | 4096 | 80300.50 | 19.60 |
| matmul-16 | tiled-16 | [16x16][16x16] | 4096 | 51376.00 | 12.54 |
| matmul-16 | tiled-32 | [16x16][16x16] | 4096 | 49989.00 | 12.20 |
| matmul-16 | tiled-8 | [16x16][16x16] | 4096 | 54446.00 | 13.29 |
| matmul-1x3-3x1 | baseline | [1x3][3x1] | 3 | 108.00 | 36.00 |
| matmul-1x3-3x1 | optimized | [1x3][3x1] | 3 | 362.50 | 120.83 |
| matmul-1x3-3x1 | forgecc | [1x3][3x1] | 3 | 400.00 | 133.33 |
| matmul-1x3-3x1 | tiled-16 | [1x3][3x1] | 3 | 466.00 | 155.33 |
| matmul-1x3-3x1 | tiled-32 | [1x3][3x1] | 3 | 454.00 | 151.33 |
| matmul-1x3-3x1 | tiled-8 | [1x3][3x1] | 3 | 466.50 | 155.50 |
| matmul-2x3-3x2 | baseline | [2x3][3x2] | 12 | 169.00 | 14.08 |
| matmul-2x3-3x2 | optimized | [2x3][3x2] | 12 | 415.00 | 34.58 |
| matmul-2x3-3x2 | forgecc | [2x3][3x2] | 12 | 513.50 | 42.79 |
| matmul-2x3-3x2 | tiled-16 | [2x3][3x2] | 12 | 518.50 | 43.21 |
| matmul-2x3-3x2 | tiled-32 | [2x3][3x2] | 12 | 502.00 | 41.83 |
| matmul-2x3-3x2 | tiled-8 | [2x3][3x2] | 12 | 496.00 | 41.33 |
| matmul-32 | baseline | [32x32][32x32] | 32768 | 262040.00 | 8.00 |
| matmul-32 | optimized | [32x32][32x32] | 32768 | 265190.50 | 8.09 |
| matmul-32 | forgecc | [32x32][32x32] | 32768 | 588234.50 | 17.95 |
| matmul-32 | tiled-16 | [32x32][32x32] | 32768 | 373529.50 | 11.40 |
| matmul-32 | tiled-32 | [32x32][32x32] | 32768 | 334760.50 | 10.22 |
| matmul-32 | tiled-8 | [32x32][32x32] | 32768 | 611702.50 | 18.67 |
| matmul-3x2-2x4 | baseline | [3x2][2x4] | 24 | 471.50 | 19.65 |
| matmul-3x2-2x4 | optimized | [3x2][2x4] | 24 | 729.50 | 30.40 |
| matmul-3x2-2x4 | forgecc | [3x2][2x4] | 24 | 1053.00 | 43.88 |
| matmul-3x2-2x4 | tiled-16 | [3x2][2x4] | 24 | 919.00 | 38.29 |
| matmul-3x2-2x4 | tiled-32 | [3x2][2x4] | 24 | 922.00 | 38.42 |
| matmul-3x2-2x4 | tiled-8 | [3x2][2x4] | 24 | 905.00 | 37.71 |
| matmul-4x3-3x5 | baseline | [4x3][3x5] | 60 | 863.50 | 14.39 |
| matmul-4x3-3x5 | optimized | [4x3][3x5] | 60 | 1249.50 | 20.82 |
| matmul-4x3-3x5 | forgecc | [4x3][3x5] | 60 | 1599.00 | 26.65 |
| matmul-4x3-3x5 | tiled-16 | [4x3][3x5] | 60 | 1264.00 | 21.07 |
| matmul-4x3-3x5 | tiled-32 | [4x3][3x5] | 60 | 1293.50 | 21.56 |
| matmul-4x3-3x5 | tiled-8 | [4x3][3x5] | 60 | 1273.50 | 21.23 |
| matmul-64 | baseline | [64x64][64x64] | 262144 | 1899924.50 | 7.25 |
| matmul-64 | optimized | [64x64][64x64] | 262144 | 1900160.00 | 7.25 |
| matmul-64 | forgecc | [64x64][64x64] | 262144 | 4304580.50 | 16.42 |
| matmul-64 | tiled-16 | [64x64][64x64] | 262144 | 2864647.00 | 10.93 |
| matmul-64 | tiled-32 | [64x64][64x64] | 262144 | 2661805.00 | 10.15 |
| matmul-64 | tiled-8 | [64x64][64x64] | 262144 | 3093836.00 | 11.80 |
| matmul-64x96-96x80 | baseline | [64x96][96x80] | 491520 | 4671828.00 | 9.50 |
| matmul-64x96-96x80 | optimized | [64x96][96x80] | 491520 | 4559460.50 | 9.28 |
| matmul-64x96-96x80 | forgecc | [64x96][96x80] | 491520 | 10783822.00 | 21.94 |
| matmul-64x96-96x80 | tiled-16 | [64x96][96x80] | 491520 | 6367927.00 | 12.96 |
| matmul-64x96-96x80 | tiled-32 | [64x96][96x80] | 491520 | 6046539.50 | 12.30 |
| matmul-64x96-96x80 | tiled-8 | [64x96][96x80] | 491520 | 7019772.00 | 14.28 |
| matmul-8 | baseline | [8x8][8x8] | 512 | 6167.00 | 12.04 |
| matmul-8 | optimized | [8x8][8x8] | 512 | 7009.00 | 13.69 |
| matmul-8 | forgecc | [8x8][8x8] | 512 | 23073.00 | 45.06 |
| matmul-8 | tiled-16 | [8x8][8x8] | 512 | 10134.00 | 19.79 |
| matmul-8 | tiled-32 | [8x8][8x8] | 512 | 9765.50 | 19.07 |
| matmul-8 | tiled-8 | [8x8][8x8] | 512 | 10074.50 | 19.68 |
| relu-1024 | baseline | [1024] | 1024 | 13348.50 | 13.04 |
| relu-1024 | optimized | [1024] | 1024 | 13488.00 | 13.17 |
| relu-1024 | forgecc | [1024] | 1024 | 11281.50 | 11.02 |
| relu-4096 | baseline | [4096] | 4096 | 53049.50 | 12.95 |
| relu-4096 | optimized | [4096] | 4096 | 61328.00 | 14.97 |
| relu-4096 | forgecc | [4096] | 4096 | 71936.50 | 17.56 |

Measured observations should be compared across rows with the same implementation and
workload family; machine noise, allocation behavior, and compiler output can affect
individual measurements.

## Compilation and artifacts

These values are separate from steady-state execution timing.

| Workload | Compilation (ms) | Generated source (bytes) | Executable (bytes) |
|---|---:|---:|---:|
| add-1024 | 930.395 | 6006 | 53960 |
| add-4096 | 885.840 | 6006 | 53960 |
| matmul-128 | 1332.234 | 17382 | 67576 |
| matmul-16 | 1427.212 | 17254 | 67576 |
| matmul-1x3-3x1 | 1299.596 | 17110 | 67576 |
| matmul-2x3-3x2 | 1104.769 | 17126 | 67576 |
| matmul-32 | 1319.410 | 17272 | 67576 |
| matmul-3x2-2x4 | 1347.584 | 17132 | 67576 |
| matmul-4x3-3x5 | 1300.891 | 17144 | 67576 |
| matmul-64 | 1285.109 | 17272 | 67576 |
| matmul-64x96-96x80 | 1280.040 | 17272 | 67576 |
| matmul-8 | 1443.718 | 17144 | 67576 |
| relu-1024 | 866.837 | 4958 | 53952 |
| relu-4096 | 957.407 | 4958 | 53952 |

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
