# Math performance benchmarks

`ArcspanMathBenchmarks` measures public Math and Scene operations using Google Benchmark. It establishes a repeatable scalar source baseline for later implementation comparisons and regression checks. The executable lives under `Benchmarks/Math`. `BenchmarkData.h` defines deterministic input generation, timed loops, and counters. Operation-specific translation units register cases, and `ComparisonBenchmarks.cpp` owns the external adapters and their sanity checks. Correctness tests continue to live under `Tests`.

## Build and run

The top-level `ARCSPAN_BUILD_BENCHMARKS` option defaults to `OFF`. With it enabled, CMake FetchContent retrieves versioned archives and checks their SHA-256 hashes. Google Benchmark is required for the executable. The two comparison libraries are independently optional and enabled by default for benchmark builds. Dependencies are scoped to the benchmark subdirectory and executable.

| Dependency | Pin | CMake option |
| --- | --- | --- |
| [Google Benchmark](https://github.com/google/benchmark/releases/tag/v1.9.4) | `v1.9.4` | `ARCSPAN_BUILD_BENCHMARKS` |
| [DirectXMath](https://github.com/microsoft/DirectXMath/releases/tag/oct2024) | `3.20` (`oct2024`) | `ARCSPAN_BENCHMARK_DIRECTXMATH` |
| [GLM](https://github.com/g-truc/glm/releases/tag/1.0.1) | `1.0.1` | `ARCSPAN_BENCHMARK_GLM` |

Run these commands from the repository root with Visual Studio 2022 and the Windows SDK installed.

```powershell
cmake -S . -B build/math-benchmarks -G "Visual Studio 17 2022" -A x64 `
    -DARCSPAN_BUILD_BENCHMARKS=ON -DBUILD_TESTING=OFF
cmake --build build/math-benchmarks --config Release --target ArcspanMathBenchmarks

$bench = ".\build\math-benchmarks\Benchmarks\Math\Release\ArcspanMathBenchmarks.exe"
& $bench --check-comparisons
& $bench --benchmark_list_tests
& $bench
& $bench '--benchmark_filter=^Arcspan/Vec3/Dot$' --benchmark_repetitions=5
```

To run the Arcspan suite alone, configure with `-DARCSPAN_BENCHMARK_DIRECTXMATH=OFF -DARCSPAN_BENCHMARK_GLM=OFF`. The `--check-comparisons` command uses a small non-timed fixture per operation with noncommuting rotations, translated transforms, and a well-conditioned inverse. It returns a nonzero exit code on a mismatch.

Google Benchmark supports filtered console runs, repetitions, aggregate statistics, JSON, and CSV. A filter that matches no registered benchmark exits with status `1`. The `Benchmarks/results` directory is ignored by Git.

```powershell
New-Item -ItemType Directory -Force Benchmarks/results | Out-Null
& $bench '--benchmark_filter=^(Arcspan|DirectXMath|GLM)/Mat4/' `
    --benchmark_min_time=0.25s --benchmark_repetitions=5 `
    --benchmark_out=Benchmarks/results/matrix.json --benchmark_out_format=json
& $bench --benchmark_out=Benchmarks/results/full-suite.csv --benchmark_out_format=csv
```

The reports include the configure-time Git revision, compiler, build configuration, target architecture, resolved production `math_backend`, and dependency versions. Reconfigure after switching revisions, and record the physical CPU model, Release optimization flags, and any run-specific settings alongside exported results. The native CSV file has a context preamble before its `name,iterations,...` header. Google Benchmark 1.9.4 derives CSV counter columns from the first reported benchmark. Every case uses `s/op` and `items_per_second` so both columns are populated in a mixed export. JSON records these counters on each successful benchmark result. See the [Google Benchmark user guide](https://github.com/google/benchmark/blob/v1.9.4/docs/user_guide.md) for filters and aggregation options.

## What the measurements include

- Most microbenchmarks process 64 independent inputs per timed iteration. The `Time` and `CPU` columns are per pass. Compare `s/op` and `items_per_second` to read time per operation and throughput. The dependent quaternion rotation case passes each result to the next call. It estimates latency with a short chain and resets the starting vector every pass. The independent rotation case lets the CPU overlap work and writes all outputs.
- The dataset and output storage are prepared outside the timed loop. The loop reads each input and writes a native result, with compiler barriers once per pass. Times include those loads and stores and the loop itself. The primary baseline uses normal Release optimizations, which can already emit SIMD instructions through compiler auto-vectorization.
- The five batch workloads process contiguous arrays of 1,024, 16,384, or 65,536 elements. Each processed element counts as one operation, so `s/op` measures seconds per element and `items_per_second` measures elements per second. Total operations equal timed iterations multiplied by the number of inputs per iteration. The console scales `s/op` to SI units such as nanoseconds. JSON and CSV store seconds, so multiply `s/op` by $10^9$ to obtain nanoseconds per operation or element. The sphere and box fixtures mix fully visible, intersecting, and rejected objects across the frustum faces. These cases write classifications so the results can be consumed without including a compaction or sorting pass.
- Cached view-projection reads use one warm camera. `SetPositionAndRefreshViewProjection` changes the position each call and includes pose validation, invalidation, and retrieval of the rebuilt view-projection. `ConstructFrustum` calls the checked Math constructor with precomputed poses and an off-center perspective projection. This isolates frustum construction from Camera cache refresh. Screen projection, unprojection, and both ray types use a warm pose.

## Comparing libraries

Each comparison starts from the same deterministic floats. The setup converts them into each library's native types before timing. Matrices and quaternions use Arcspan's application order. DirectXMath receives row matrices and uses its row-vector transform and application-order quaternion product. GLM receives transposed matrices as columns, so the adapter evaluates `B * A` for Arcspan's `A * B` and `M * v` for the transposed matrix's column-vector transform. GLM also reverses the quaternion operands to preserve application order. The homogeneous vector transform uses W = 1 and does no perspective division. These cases require no change of coordinate handedness. [DirectXMath quaternion convention](https://learn.microsoft.com/en-us/windows/win32/api/directxmath/nf-directxmath-xmquaternionmultiply)

The libraries get the same Release configuration. DirectXMath uses its default SIMD implementation. GLM uses its standard native storage and compiler defaults. Arcspan's `tryInverse` performs checked, scaled inversion in double and stores floats. The DirectXMath and GLM inverses use their general native APIs on the same well-conditioned affine matrices. The comparison measures the public calls, including their different validation and numerical contracts. The normalization inputs are ordinary nonzero vectors. Edge-case handling and native type sizes can also affect the measured cost.

### Comparing Mat4 kernels

`ArcspanScalar/Mat4/Multiply` and `ArcspanSSE2/Mat4/Multiply` call the private kernels through the same compile-time benchmark template. They use the same native `Mat4` inputs and output array. `Arcspan/Mat4/Multiply` measures the production public operator and uses the backend named in the report's `math_backend` field. All three names have corresponding `Batch/MultiplyMatrices` cases. A supported x86-64 benchmark build includes both direct kernels regardless of the production choice. The SSE2 cases are omitted on unsupported targets.

```powershell
& $bench '--benchmark_filter=^((Arcspan|ArcspanScalar|ArcspanSSE2|DirectXMath|GLM)/Mat4/Multiply|(Arcspan|ArcspanScalar|ArcspanSSE2)/Batch/MultiplyMatrices/(1024|16384|65536))$' `
    --benchmark_min_time=0.25s --benchmark_min_warmup_time=0.05 --benchmark_repetitions=5 `
    --benchmark_enable_random_interleaving=true `
    --benchmark_out=Benchmarks/results/mat4-kernels.json --benchmark_out_format=json
```

Use the median `s/op` values to calculate `Scalar time / SSE2 time` for the same dataset size. Use the per-case coefficient of variation when interpreting a difference between the direct kernel and the public operator. [Backend design and results](MathSIMD.md)

### Comparing Vec3 and Vec4 kernels

`ArcspanScalar/Vec3` and `ArcspanSSE2/Vec3` use the same input generation, result types, and inlined call boundary. `Vec4` follows the same pattern. The `Length` benchmark converts the Vec3 proxy to float on the public path and evaluates the magnitude directly on the kernel paths. The tests cover non-unit W, while the `Vec4/Transform` benchmark keeps W at one to share the existing DirectXMath and GLM dataset.

```powershell
& $bench '--benchmark_filter=^(ArcspanScalar|ArcspanSSE2|DirectXMath|GLM)/Vec[34]/' `
    --benchmark_min_time=0.25s --benchmark_min_warmup_time=0.05 --benchmark_repetitions=5 `
    --benchmark_enable_random_interleaving=true `
    --benchmark_out=Benchmarks/results/vector-kernels.json --benchmark_out_format=json
```

For the public API, build separate Release binaries with `ARCSPAN_MATH_BACKEND=SCALAR` and `ARCSPAN_MATH_BACKEND=SSE2`, and filter on `^Arcspan/Vec[34]/`. Run the binaries close together with the same power plan and alternate their order. The report's `math_backend` field names the selected family. The SSE2 family can use scalar for individual vector operations, so use the direct cases to compare their kernels. [Phase 2 results](MathSIMD.md#phase-2-vector-kernels)

### Comparing quaternion kernels

`Arcspan/Quat/` measures the public API. It includes multiplication and normalization in both return-by-value and in-place forms, independent and dependent vector rotation, matrix conversion, dot, length, checked inverse through `getInv()`, Nlerp, and Slerp. Each in-place case copies the current input before updating it, so the next pass starts from the original dataset. The inverse case uses ordinary nonzero inputs on which the check succeeds.

`ArcspanScalar/Quat/` and `ArcspanSSE2/Quat/` measure the candidate private kernels. The corresponding direct cases use the same fixture, native output, and inlining boundary. The SSE2 cases are available on supported targets in either production configuration. The public multiplication comparison with DirectXMath and GLM keeps its existing dataset and registration.

```powershell
& $bench '--benchmark_filter=^Arcspan(Scalar|SSE2)/Quat/' `
    --benchmark_min_time=0.25s --benchmark_min_warmup_time=0.05 --benchmark_repetitions=5 `
    --benchmark_enable_random_interleaving=true `
    --benchmark_out=Benchmarks/results/quaternion-kernels.json --benchmark_out_format=json
```

For public timings, filter on `^Arcspan/Quat/` in separate forced `SCALAR` and `SSE2` Release builds. Alternate builds between runs. Use median seconds per operation and the coefficient of variation from the individual records. The public SSE2 family selects packed arithmetic per operation. [Phase 3 results](MathSIMD.md#phase-3-quaternion-kernels)

### Transform and TRS kernels

`Arcspan/Transform` covers matrix conversion, application, composition, checked inverse and normal operations, and interpolation. The checked cases retain both the success flag and the output. `ArcspanScalar/Transform` and `ArcspanSSE2/Transform` use the same inputs for the private matrix, point, vector, and composition kernels. The existing `Arcspan/Batch/TransformPoints` cases also exercise the public point path with 1,024, 16,384, and 65,536 independent transforms and points.

```powershell
& $bench '--benchmark_filter=^Arcspan(/(Transform/|Batch/TransformPoints/)|(Scalar|SSE2)/Transform/)' `
    --benchmark_min_time=0.16s --benchmark_min_warmup_time=0.05 --benchmark_repetitions=6 `
    --benchmark_enable_random_interleaving=true `
    --benchmark_out=Benchmarks/results/transform.json --benchmark_out_format=json
```

Run the public filter on both revisions with each forced backend. Use the same public registrations on the main revision for cases added in Phase 4 and alternate main and Phase 4 within each backend. Compare the medians of the individual `s/op` records, and use the CPU-time field for total batch execution time. [Phase 4 results](MathSIMD.md#phase-4-transform-and-trs-kernels)

### Batch API

The existing `Arcspan/Batch/TransformPoints` benchmark uses a different transform for every point. `TransformPointsShared`, `TransformVectorsShared`, `TransformDirectionsShared`, and `RotateVectorsShared` each reuse one object across the input. `TransformPointsPairwise` and `MultiplyMatricesPairwise` use separate contiguous input spans. Compare only registrations with the same operation and size.

`ArcspanLoop` calls the existing individual API on every element. `ArcspanScalar` and `ArcspanSSE2` call private kernels with valid disjoint spans, including coefficient preparation and output stores. `Arcspan` measures the selected public batch function, including its span validation. A shared size of 17 measures a one-element tail alongside the sizes 16, 256, 1,024, 16,384 and 65,536.

```powershell
& $bench '--benchmark_filter=^Arcspan(Loop|Scalar|SSE2)?/Batch/(Transform(Points|Vectors|Directions)Shared|RotateVectorsShared|TransformPointsPairwise|MultiplyMatricesPairwise)/' `
    --benchmark_min_time=0.08s --benchmark_min_warmup_time=0.025 --benchmark_repetitions=4 `
    --benchmark_enable_random_interleaving=true `
    --benchmark_out=Benchmarks/results/batch.json --benchmark_out_format=json
```

Use the `s/op` and `items_per_second` counters for per-element comparisons. The reported CPU time is for a complete batch. [Phase 5 results](MathSIMD.md#phase-5-batch-mathematics)

## Initial baseline

The December 30, 2026 run used an AMD Ryzen 7 5800H with 16 logical processors, Windows x64, and MSVC 19.38.33140.0. The Release build used `/O2 /Ob2 /DNDEBUG /fp:precise` with the dependency pins above. The measured implementation commit was `3cbd37d883debb4909f1d12b07901300bd91d4b1`. This is a single-host sample. Each displayed value is the median CPU time per operation or element from five randomly interleaved repetitions. Runs used a 0.25-second minimum and a 0.05-second warmup.

| Comparison | Arcspan (ns/op) | DirectXMath (ns/op) | GLM (ns/op) |
| --- | ---: | ---: | ---: |
| Vec3 dot | 1.83 | 0.74 | 1.09 |
| Mat4 multiply | 15.69 | 4.58 | 20.60 |
| Mat4 inverse | 203.81 | 15.04 | 28.77 |

| Arcspan workload | Median ns/op or ns/element | Million ops or elements/s |
| --- | ---: | ---: |
| Independent quaternion-vector rotation | 17.66 | 56.64 |
| Dependent quaternion-vector rotation | 26.38 | 37.91 |
| Cached camera view-projection | 8.50 | 117.63 |
| Set position and refresh view-projection | 359.68 | 2.78 |
| Construct frustum | 414.17 | 2.41 |
| Transform points, 65,536 | 116.56 | 8.58 |
| Cull spheres, 65,536 | 148.35 | 6.74 |
| Cull AABBs, 65,536 | 156.46 | 6.39 |

The checked inverse and dirty camera path are higher-cost operations to profile if they occur frequently in a frame. For scenes with large bound counts, the batch culling cases help expose the combined cost of classification and walking the data. The independent quaternion rotation case had about 15% CPU-time coefficient of variation in this run, so use repeat distributions before drawing conclusions from small changes.

The default Release build completed without a dependency download. The comparison-enabled build registered and smoke-ran all 61 cases. Each external library passed seven comparison checks. The Arcspan-only build registered 47 cases. The JSON export contained all 61 smoke results, and the CSV export contained all three sphere batch sizes with time and throughput counters.

## Extending the suite

Add a named case under `Library/Type/Operation` or `Library/Batch/Operation/Size`. Generate a fixed dataset before the `benchmark::State` loop, use `Measure` for independent operations that return a value, and use the existing `RecordWork` counters for a dependent workload. Keep conversions, cache setup, and correctness checks outside the timed region unless their cost is the stated target. For a future SIMD implementation, reuse the same inputs and output contract and register it under a separate prefix, such as `ArcspanSSE`, `ArcspanAVX2`, or `ArcspanBatchSIMD`.

These runs are single-threaded and repeat fixed datasets. They include the working-set effects of the tested layouts, and can shift with CPU frequency, cache pressure, thermals, or background load. Treat small differences within repeat variation as inconclusive. Use matching machine settings, workload sizes, build flags, and dependency versions for comparisons. Treat the results as a guide to profiling the frame workload, where caller code and data access patterns add costs of their own.
