# WoWAssetLibrary — Regression baseline

## W0.1 — Git and build baseline

Verification reported 2026-12-07. Build and test validation complete; M0 tag established as reported by the user.

| Item | Value |
|---|---|
| Branch | `feature/refactor` |
| Baseline commit | `661e6c6038ea26c92a0cf36d54fbe15d851137cd` |
| Commit message | added 4cc logic to blp files |
| Working tree | Clean at initial Git verification |
| Remote | Up to date with origin/feature/refactor at initial verification |
| M0 tag | `pre-architecture-refactor` at `f9163aa412b11a3f1d1b8ab4acc919110c60bf7f` (user-reported; documentation commit) |
| Project | WoWAssetLibrary 0.1.0 |
| Platform | Windows x64 |
| Language | C++20, extensions disabled |
| Compiler | MSVC 19.51.36260.0 (Debug CMake compiler record) |
| CMake | 4.4.4 |
| Ninja | 1.13.2 |
| GoogleTest | v1.17.0 |
| nlohmann/json | v3.11.3 |

### Build reproduction

Run from the repository root in an initialized x64 MSVC environment, using fresh baseline directories:

```cmd
cmake --preset x64-debug -B out/baseline/x64-debug
cmake --build out/baseline/x64-debug --parallel
ctest --test-dir out/baseline/x64-debug --output-on-failure
cmake --preset x64-release -B out/baseline/x64-release
cmake --build out/baseline/x64-release --parallel
ctest --test-dir out/baseline/x64-release --output-on-failure
```

| Configuration | Build | Passed | Failed |
|---|---|---:|---:|
| Debug | Successful | 1649 | 0 |
| Release | Successful | 1649 | 0 |

Results are user-reported local executions, not independently executed by the assistant. Compiler warnings were not recorded. Release compiler version was not separately captured. Root, test and inspector CMake files, presets and ignore rules were reviewed; production src/CMakeLists.txt was not supplied. F-001 registration was inspected; F-001 and F-018 inclusion was locally confirmed by the user. No production changes were made during this checkpoint.

## W0.2 — Reference outputs (complete)

Native inputs are ignored under `resources/models/wow.export/`, preserving the source hierarchy. Committed schema-v1 JSON snapshots in `tests/regression/baselines/` use canonical FNV-1a 64-bit checksums; integer bytes are little-endian and floats use exact bit representations. The snapshots themselves are the authoritative detailed reference, including resource paths/IDs/checksums, bounds, geometry attributes and indices, sections, ordered effective render batches, shader traits, texture bindings, decoded mip pixels and exported file sizes/checksums.

| Property | DesolaceRock01 | SwampSorrowCanopyTree02 |
|---|---:|---:|
| Vertices | 191 | 195 |
| Indices | 948 | 525 |
| Triangles | 316 | 175 |
| Sections / batches | 1 / 1 | 4 / 4 |
| Unique textures | 1 | 3 |
| Native resources | 4 | 6 |
| Decoded mipmaps | 11 | 33 |
| Export files | 3 | 5 |
| Blend modes | Opaque | Opaque, Masked |
| BLP compression | DXT1 | DXT5 |

Rock model/skin IDs: 201610/507026; texture 201609. Tree model/skin IDs: 190419/494860; trunk 190374, canopy 190416, vines 191272. Rock, trunk and canopy are 1024×1024; vines 512×1024. Tree batch order: opaque trunk, masked canopy, masked vines, masked trunk. All five batches fully resolved. Reference exports visually validated in Blender (user-reported); no independent image inspection during this documentation update.

Independent repeat captures matched both committed references semantically and by SHA-256 JSON file hash (user-reported). This establishes determinism in the tested environment, not across arbitrary platforms. Do not silently regenerate baselines. Input changes must be distinguished from behavior changes; intentional semantic or export changes require explicit approval and reviewed snapshot updates.

## W0.3 — Real-asset integration tests (complete)

`WOW_BUILD_INTEGRATION_TESTS` is OFF by default; enable with unit tests enabled. `WOW_REGRESSION_ASSET_ROOT` overrides the default native input root. Explicitly enabled tests fail clearly for missing references or required inputs. Tests verify native resources, capture through production APIs into temporary output directories, compare snapshots and clean up. The standalone comparison utility distinguishes input, behavior and export differences.

| Configuration | Unit tests | Integration tests | Total passed | Failed |
|---|---:|---:|---:|---:|
| Debug | 1705 | 2 | 1707 | 0 |
| Release | 1705 | 2 | 1707 | 0 |

Integration cases: `ModelRegressionTests.DesolaceRock01`, `ModelRegressionTests.SwampSorrowCanopyTree02`. Counts and results are local user-reported validation. Coverage is limited to these assets; no claim of exhaustive shader/format coverage.

### Routine validation (PowerShell, repository root)

```powershell
cmake --preset x64-debug -DWOW_BUILD_INTEGRATION_TESTS=ON
cmake --build --preset x64-debug --parallel
ctest --preset x64-debug --output-on-failure
cmake --preset x64-release -DWOW_BUILD_INTEGRATION_TESTS=ON
cmake --build --preset x64-release --parallel
ctest --preset x64-release --output-on-failure
```

Configure once per build directory or when options change. For targeted integration runs: `ctest --preset x64-debug -L integration --output-on-failure`. Full Debug and relevant integration tests before commits; full Release at workstream completion; visual and performance checks at milestones. Manual capture is not routine.

### Independent capture and determinism reproduction

Use fresh output paths (capture refuses existing output directories/snapshots).

```powershell
$root = "resources/models/wow.export"
$capture = ".\out\build\x64-debug\tests\regression\wow_regression_capture.exe"
$baselines = "tests/regression/baselines"
$generated = "resources/generated/regression/repeat-$([guid]::NewGuid())"
New-Item -ItemType Directory -Path $generated
$models = @{
    DesolaceRock01 = "world/kalimdor/desolace/passivedoodads/rocks/desolacerock01"
    SwampSorrowCanopyTree02 = "world/azeroth/swamposorrow/passivedoodads/trees/swampsorrowcanopytree02"
}
foreach ($name in $models.Keys) {
    $stem = $models[$name]
    & $capture capture $root "$stem.m2" "$stem.manifest.json" "$generated/$name" "$generated/$name.json"
    if ($LASTEXITCODE -ne 0) { throw "Capture failed: $name" }
    & $capture compare "$baselines/$name.json" "$generated/$name.json"
    if ($LASTEXITCODE -ne 0) { throw "Comparison failed: $name" }
    if ((Get-FileHash "$baselines/$name.json").Hash -ne (Get-FileHash "$generated/$name.json").Hash) { throw "JSON differs: $name" }
}
```

## W0.4 — Performance baseline (execution time complete)

Release x64, Windows, warm-cache workload; `std::chrono::steady_clock`, three excluded warmups and 20 measured iterations per operation per asset (240 measured samples total). Native inputs verified against snapshots before timing. Median is the primary comparison statistic; preserve all observations. Hardware and exact benchmark compiler version were not separately recorded; record CPU, RAM, storage, OS, compiler and machine load for future comparisons. No memory or allocation measurements were captured.

```powershell
& .\out\build\x64-release\tests\regression\wow_regression_benchmark.exe "resources/models/wow.export" "tests/regression/baselines"
```

| Operation | Boundary |
|---|---|
| M2_SKIN_read | Native file loading |
| M2_SKIN_parse_and_assemble_memory | Parsing and reconstruction from preloaded bytes |
| manifest_aware_load | Manifest, resource resolution, parsing and reconstruction |
| BLP_read_parse_decode_all_mips | Read, parse and decode every unique texture and mip |
| OBJ_MTL_TGA_export | Export already reconstructed model, including exporter texture processing |
| load_and_export | Manifest-aware loading and textured export |

Temporary directory setup/cleanup excluded; operations overlap and are not additive. Warm-cache reads do not represent cold disk performance. No timing assertions in correctness tests.

### DesolaceRock01 (milliseconds)

| Operation | Minimum | Median | Mean | Maximum |
|---|---:|---:|---:|---:|
| M2_SKIN_read | 0.166300 | 0.168350 | 0.168730 | 0.175100 |
| M2_SKIN_parse_and_assemble_memory | 0.033600 | 0.034350 | 0.034600 | 0.037200 |
| manifest_aware_load | 0.407400 | 0.427950 | 0.433735 | 0.540900 |
| BLP_read_parse_decode_all_mips | 4.761900 | 5.035250 | 5.039325 | 5.316200 |
| OBJ_MTL_TGA_export | 12.810500 | 13.222800 | 13.374000 | 14.084000 |
| load_and_export | 13.383300 | 14.068050 | 14.031635 | 14.724500 |

### SwampSorrowCanopyTree02 (milliseconds)

| Operation | Minimum | Median | Mean | Maximum |
|---|---:|---:|---:|---:|
| M2_SKIN_read | 0.163700 | 0.169000 | 0.172490 | 0.224100 |
| M2_SKIN_parse_and_assemble_memory | 0.026600 | 0.026700 | 0.026790 | 0.027500 |
| manifest_aware_load | 0.432400 | 0.441800 | 0.455310 | 0.593800 |
| BLP_read_parse_decode_all_mips | 26.051900 | 26.224450 | 26.426865 | 27.534400 |
| OBJ_MTL_TGA_export | 36.578900 | 37.479500 | 37.641470 | 39.969300 |
| load_and_export | 37.566400 | 38.298600 | 41.285685 | 93.745700 |

Tree end-to-end maximum (93.745700 ms) is retained; cause unknown. Texture processing and export dominate these workloads; no isolated attribution to codec, I/O or allocations is established. These small models do not represent regional import performance. F-070 remains open for memory profiling and final comparison.

## M1 — Regression ready (established at d3b67ee)

All seven W0 implementation batches validated; no production changes reported. Both models reproducibly validated; both full suites pass. Reference snapshots committed by user. Benchmark commit and final documentation commit/tag require local confirmation. Before W1, verify clean working tree, confirm production files unchanged relative to M0, commit documentation and establish annotated `refactor-regression-ready` tag. Record exact W0 commit identities in Git; no unknown hashes invented. See roadmap for subsequent gates.

## W1.4 — Performance checkpoint (2026-12-08)

Original W0 measurements above remain unchanged. M1 was subsequently established at `d3b67ee` with tag `refactor-regression-ready`. W1.4 validated 2026-12-08 and committed at dc26cad. BinaryFile and M2Container are move-only; borrowing accessors reject temporary owners. BinaryFile::releaseData() && transfers allocation, empties the buffer and preserves the path. BinaryReader and ChunkReader remain copyable with independent cursors; direct temporary owning ranges are rejected, but explicit dangling spans remain caller responsibility. ChunkView and subreaders borrow storage, not the originating reader. M2Container moves reset storage and metadata to a safe empty state, not a parsed model. parse(span) retains independent ownership; parseOwned(vector by value) transfers allocation when passed an rvalue. Both share metadata validation before attaching storage. M2ModelLoader accepts an existing container; private loadParsed and friendship with WowExportModelLoader permit reuse of the validated header. Manifest-aware loading eliminates two full M2 buffer copies and one container and header parsing pass; filesystem loading eliminates one copy. Offset semantics remain unchanged for W1.5.

Validation: user reported full Debug and Release suites passing, both reference regressions passing, unchanged committed snapshots and clean whitespace checks. Expected 1,745 runtime tests per configuration (1,732 + 15 new - 2 obsolete copy tests); 82 new compile-time assertions. Two obsolete M2Container copy tests were removed after a compiler error exposed the intentional contract change. Ownership, zero-copy allocation transfer, moved-from safety, diagnostic equivalence and selected loader output equivalence are covered. No new CMake test files. F-014 resolved; F-015 W1.4 scope validated, broader W3.10 lifetime audit remains open; F-008 remains open. No new milestone tag. Next: W1.5 after commit.

Release benchmark output supplied by user; same benchmark methodology assumed (three warmups, 20 measured iterations). All times are milliseconds. Positive improvement denotes lower median time.

### DesolaceRock01

| Operation | Min | Median | Mean | Max | W0 median | Improvement |
|---|---:|---:|---:|---:|---:|---:|
| M2_SKIN_read | 0.165700 | 0.167350 | 0.167945 | 0.171800 | 0.168350 | 0.59% |
| M2_SKIN_parse_and_assemble_memory | 0.033800 | 0.034500 | 0.034800 | 0.037500 | 0.034350 | -0.44% |
| manifest_aware_load | 0.387400 | 0.396500 | 0.403980 | 0.489400 | 0.427950 | 7.35% |
| BLP_read_parse_decode_all_mips | 4.388400 | 4.536150 | 4.557955 | 5.061100 | 5.035250 | 9.91% |
| OBJ_MTL_TGA_export | 12.478800 | 12.903100 | 14.756180 | 43.892300 | 13.222800 | 2.42% |
| load_and_export | 12.724200 | 13.654200 | 13.752670 | 15.369900 | 14.068050 | 2.94% |

### SwampSorrowCanopyTree02

| Operation | Min | Median | Mean | Max | W0 median | Improvement |
|---|---:|---:|---:|---:|---:|---:|
| M2_SKIN_read | 0.166700 | 0.170250 | 0.172790 | 0.214300 | 0.169000 | -0.74% |
| M2_SKIN_parse_and_assemble_memory | 0.033000 | 0.034100 | 0.034135 | 0.037300 | 0.026700 | -27.72% |
| manifest_aware_load | 0.412200 | 0.421750 | 0.425255 | 0.455300 | 0.441800 | 4.54% |
| BLP_read_parse_decode_all_mips | 25.233400 | 26.010650 | 25.966840 | 26.714700 | 26.224450 | 0.82% |
| OBJ_MTL_TGA_export | 36.000000 | 36.780850 | 37.874365 | 44.751600 | 37.479500 | 1.86% |
| load_and_export | 36.049900 | 36.754950 | 38.164410 | 53.881200 | 38.298600 | 4.03% |

Manifest-aware median savings: 0.03145 ms (rock), 0.02005 ms (tree). End-to-end savings: 0.41385 ms and 1.54365 ms. Tree in-memory parsing increased 0.00740 ms (27.72%); monitor rather than infer causality. Rock export maximum 43.8923 ms is retained. Unchanged BLP code also shows timing variation; one before/after run cannot isolate causality. No memory profiling or regional throughput measurements; F-070 remains open. At 5,000 serial unique models with equal asset mix, illustrative end-to-end savings are 4.89375 seconds, not a measured regional result. Operations overlap and savings must not be added.

## Final W1 performance checkpoint (2026-12-10)

User-supplied Release warm-cache benchmark, three warmups and twenty measured iterations per operation. All times in milliseconds. Positive delta means slower than W0.

### DesolaceRock01

| Operation | Min | Median | Mean | Max | W0 median | W1.4 median | Delta vs W0 |
|---|---:|---:|---:|---:|---:|---:|---:|
| M2_SKIN_read | 0.166600 | 0.170400 | 0.189035 | 0.422000 | 0.168350 | 0.167350 | +1.22% |
| M2_SKIN_parse_and_assemble_memory | 0.040200 | 0.040700 | 0.040765 | 0.041800 | 0.034350 | 0.034500 | +18.49% |
| manifest_aware_load | 0.413400 | 0.426200 | 0.440950 | 0.535100 | 0.427950 | 0.396500 | -0.41% |
| BLP_read_parse_decode_all_mips | 4.677600 | 5.022950 | 5.159920 | 6.261500 | 5.035250 | 4.536150 | -0.24% |
| OBJ_MTL_TGA_export | 13.002400 | 13.624050 | 15.206835 | 41.381800 | 13.222800 | 12.903100 | +3.03% |
| load_and_export | 13.432900 | 14.542100 | 14.460665 | 15.781600 | 14.068050 | 13.654200 | +3.37% |

### SwampSorrowCanopyTree02

| Operation | Min | Median | Mean | Max | W0 median | W1.4 median | Delta vs W0 |
|---|---:|---:|---:|---:|---:|---:|---:|
| M2_SKIN_read | 0.175100 | 0.181600 | 0.196405 | 0.338900 | 0.169000 | 0.170250 | +7.46% |
| M2_SKIN_parse_and_assemble_memory | 0.031600 | 0.031750 | 0.032415 | 0.042700 | 0.026700 | 0.034100 | +18.91% |
| manifest_aware_load | 0.409500 | 0.440800 | 0.444120 | 0.525900 | 0.441800 | 0.421750 | -0.23% |
| BLP_read_parse_decode_all_mips | 26.243000 | 27.290600 | 27.400380 | 29.548300 | 26.224450 | 26.010650 | +4.07% |
| OBJ_MTL_TGA_export | 37.462700 | 38.891650 | 38.937235 | 40.614500 | 37.479500 | 36.780850 | +3.77% |
| load_and_export | 38.605700 | 40.078000 | 40.784650 | 45.123500 | 38.298600 | 36.754950 | +4.65% |

Performance accepted for W1 by user. Single-run historical measurements cannot isolate code effects from environmental variation; no historical checkout or repeat required. Rock export maximum 41.3818 ms demonstrates variability. In-memory parsing increased 6.35 and 5.05 microseconds relative to W0; monitor rather than infer causality. No memory or regional throughput measurements added.

### Future benchmark protocol

Use Release, same reference assets and options, warm filesystem cache and minimal competing activity. Execute five independent runs, each with three warmups and twenty measured iterations per operation (100 measured total). Preserve each run's min, median, mean and max; compare arithmetic mean of five run medians and report sample standard deviation of those medians. Record commit, build configuration and environment. Keep historical single-run results labeled as such; the next five-run checkpoint establishes a new repeatability reference.

## W1 exit gate — 2026-12-10

E1: F-008 closed for the current production library and inspector scope, not as a proof of every possible runtime path. The initial inventory contained 400 textual value/error candidates across 41 files, including non-Result accesses. The E1 patch changes 19 source files, removes 67 lvalue error extraction sites and adds three owned-buffer parsing calls. Final archive-overlay inspection confirmed these counts, no obsolete M2Array or ErrorCode.h references, no direct SKIN-to-M2 header includes, centralized filesystem normalization, and no arrow-based consumer accesses (only internal Result delegation). No public API or test count changes in E1. User confirmed both full builds, real-asset regressions, unchanged snapshots and Git checks; all six CLI smoke tests returned zero with corrected inputs. Expected 1,826 tests per configuration, +119 versus M1 and +177 versus M0. CLI logs confirm 191/195 vertices, 316/175 triangles, 1/4 sections and exact native bounding boxes for rock/tree. This is not a fresh local MSVC build or a formal control-flow proof.

E2: Final single-run Release benchmark accepted by user; manifest-aware load within 0.5% of W0, end-to-end +3.37%/+4.65%, in-memory parse +6.35/+5.05 microseconds. Causality and repeatability are unestablished. No optimization changes required. Historical results retained; future checkpoints use five independent runs, three warmups and twenty measured iterations each, mean of run medians and sample standard deviation, retaining individual results. See RegressionBaseline.md.

E3: W1 foundation objectives met. F-015 broader lifetime audit (W3.10), F-016 diagnostics outside W1 scope, F-019/F-020 native format follow-on (W2.4–10), F-022 header validation follow-on (W2.7–10), and F-029 common math follow-on (W3.2) remain open. Other findings retain their existing dispositions. W2 starts with BC relocation, compressed size and BLP classification/ownership, then M2 and SKIN native organization. No new format features or engine integration in this checkpoint.

E4: W1 committed and pushed on feature/refactor at da8ae09 (user reported). M2 tag remains reserved for W2 completion.


## W2.1 — Relocate BC

Acceptance record prepared for application only after successful local validation. BC headers, implementation and two test files move to `formats/codecs/` (under `include/wow/`, `src/` and `tests/` respectively). Namespace becomes `wow::formats::codecs`; no compatibility alias. BLP decoder imports and both CMake source lists migrate. The existing `wow::assets` target, codec algorithms, signatures apart from qualification, diagnostics and test assertions remain unchanged. The supplied source inventory contains no other old-path or old-namespace consumers, including inspector and regression sources. F-025 remains open for W2.2 shared compressed-size calculations.

Expected acceptance: 1,826 tests per configuration, including both real-asset regressions; unchanged committed snapshots and clean Git whitespace checks. No new tests or benchmark required for this relocation. GCC C++20 syntax checks of both affected production translation units passed; full MSVC/runtime validation is the local acceptance gate, not independently executed here. No commit hash assigned.

## W2.2 — Shared compressed size

W2.1 builds and tests passed in both configurations and changes were committed and pushed (user reported; hash not supplied). W2.2 centralizes BC block dimensions, byte sizes, and checked payload calculation in `formats/codecs/BcLayout.h`. Both BLP parsing and BC decoding consume the shared layout; BLP retains its uint32 size limit and original error mapping, while decoding retains its platform size limit and diagnostics. No pixel algorithms or native records change. F-025 is resolved upon acceptance. Seven new unit tests cover minimum, partial and exact blocks, zero dimensions, unsupported format, caller limit and overflow. Expected acceptance: 1,833 tests in each configuration, both real-asset regressions passing and snapshots unchanged. Apply this record only after validation. No new benchmark measurements recorded; W2 exit benchmark remains required.

## W2.3 — BLP classification/ownership

W2.2: user reported 1,833 passing tests after refreshing extracted source timestamps, and committed and pushed. W2.3 shares encoding support classification between parser and inventory; inventory labels remain presentation policy. `parseOwned` transfers a file vector and compacts ordered validated mipmaps in place; unordered payloads fall back to independent compact allocation. Borrowed parsing and independent texture copies remain supported. Borrowed texture accessors reject temporaries. Export and regression file consumers transfer ownership; inspector inspection retains original bytes for comparison. Native offsets, compact payload offsets, diagnostics and decoded pixels are intended unchanged. Transferred allocation may retain original file capacity. F-026 and F-063 retain later follow-on work. Four runtime tests and four compile-time assertions added; expected 1,837 tests per configuration, two real-asset regressions and unchanged snapshots. Apply only after local acceptance. No new benchmark measurements.


## W2.4–W2.5 — M2 materials and textures

Conditional acceptance record: apply after local validation. W1 already migrated both parsers to io::ArrayDescriptor and io::parseArray; retain those implementations. Consolidate each native record and its parser declaration in M2Material.h and M2Texture.h, with corresponding M2Material.cpp and M2Texture.cpp. Retain parser class names, signatures, serialized layouts, validation, diagnostic offsets and filename handling. Migrate loader, inspector, tests and production CMake; remove obsolete parser headers and sources. F-019/F-020 are satisfied for these two parsers; F-024 partially addressed, remaining native families pending. Existing tests retained; expected 1,837 tests per configuration assuming W2.3 accepted. W2.3 acceptance was not explicitly reported at preparation time. No benchmark measurements added.

Remaining delivery groups: W2.6–8, W2.9–10, W2.11–12. Enhanced regression for W2.6–8 and W2.11–12: all six CLI smoke tests, additional representative assets compared against pre-package outputs, Blender visual checks, and five-run before/after Release benchmarks. Keep committed snapshots unchanged.
