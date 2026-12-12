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

Conditional acceptance record: apply after local validation. W1 already migrated both parsers to io::ArrayDescriptor and io::parseArray; retain those implementations. Consolidate each native record and its parser declaration in M2Material.h and M2Texture.h, with corresponding M2Material.cpp and M2Texture.cpp. Retain parser class names, signatures, serialized layouts, validation, diagnostic offsets and filename handling. Migrate loader, inspector, tests and production CMake; remove obsolete parser headers and sources. F-019/F-020 are satisfied for these two parsers; F-024 partially addressed, remaining native families pending. Existing tests retained; expected 1,837 tests per configuration assuming W2.3 accepted. User subsequently confirmed W2.3 and W2.4–5 tests passed. No benchmark measurements added.

Remaining delivery groups: W2.6–8, W2.9–10, W2.11–12. Enhanced regression for W2.6–8 and W2.11–12: all six CLI smoke tests, additional representative assets compared against pre-package outputs, Blender visual checks, and five-run before/after Release benchmarks. Keep committed snapshots unchanged.


## W2.6–W2.8 — M2 parsing infrastructure

Conditional acceptance: apply after enhanced local validation. W1 already implemented shared array parsing, header validation, binary math and move-only container ownership with parseOwned; retain those contracts. Consolidate vertex, header and container parser declarations with their native records; combine container implementation and parser in M2Container.cpp. Rename lookup family files to M2Lookup.h/.cpp, retaining parser class names. Header vertex range validation now uses M2VertexRecordSize instead of literal 48. Migrate all supplied consumers and CMake. F-019/F-020/F-022 satisfied for M2 scope; F-024 M2 scope addressed, SKIN remains; F-026 container scope already satisfied by W1, W5.8 remains. F-023 remains open: minimum-range-only checks for unsupported records are not full validation. Existing tests retained; expected 1,837 per configuration. Enhanced gate requires unchanged snapshots, six CLI smoke tests, expanded asset exports and visual comparisons, five before/after benchmark runs. No new measurements or local MSVC results claimed.


## W2.6–8 — Actual acceptance evidence
User confirmed compilation and full unit suites passing (expected 1,837 per configuration). Functional runner: 34 passed, one expected Waterfall textured-export rejection, zero unexpected failures, seven skips (five intentional and two missing reference comparisons), 17.43 seconds. Committed snapshots unchanged. Four models: rock, tree, statue and Waterfall; all primary parsing, assembly and geometry exports passed; first three textured exports passed. Three Waterfall LOD SKIN inspections passed. Waterfall native rendering remains unresolved and native bounds differ; no new feature work. LOD header offset 44 values 240, 448, 671 suggest cumulative vertex bases, not yet verified semantically. Supplementary references established after W2.8, not proof of before/after byte equality. Visual post-package comparison not independently confirmed. Performance accepted for progression, no rerun. Five independent Release runs, 3 warmups and 20 measurements each; mean of run medians and sample SD in ms. All runs retained.

| Asset / operation | Before mean ± SD | After mean ± SD | Change |
|---|---:|---:|---:|
| Rock read | 0.168560 ± 0.001917 | 0.170540 ± 0.004898 | +1.17% |
| Rock parse/assemble | 0.042560 ± 0.001366 | 0.043280 ± 0.001449 | +1.69% |
| Rock manifest load | 0.410630 ± 0.003598 | 0.415420 ± 0.018145 | +1.17% |
| Rock BLP | 4.744460 ± 0.163021 | 4.729680 ± 0.184834 | -0.31% |
| Rock export | 16.338200 ± 5.341473 | 13.537800 ± 0.487457 | -17.14% |
| Rock load/export | 14.145330 ± 0.585284 | 13.983150 ± 0.339736 | -1.15% |
| Tree read | 0.171870 ± 0.005259 | 0.168670 ± 0.001875 | -1.86% |
| Tree parse/assemble | 0.040260 ± 0.004465 | 0.036370 ± 0.005133 | -9.66% |
| Tree manifest load | 0.429350 ± 0.006125 | 0.430910 ± 0.008005 | +0.36% |
| Tree BLP | 26.451050 ± 0.608230 | 26.101610 ± 0.537020 | -1.32% |
| Tree export | 38.445930 ± 1.566663 | 38.138920 ± 1.367215 | -0.80% |
| Tree load/export | 38.583970 ± 1.231280 | 41.265470 ± 4.035834 | +6.95% |

Rock export baseline run 5 median 25.8477 ms inflated the mean; tree combined operation increased 6.95% with increased variability, without matching isolated load/export slowdown. Cause unverified. No exclusions.

## W2.9–10 — SKIN consolidation
Conditional acceptance: apply after local validation. Move native SKIN headers, implementations and tests under formats/m2/skin; namespace wow::formats::m2::skin. Consolidate four parser declarations into native record headers and merge topology implementation with parser; retain existing shared array and binary math readers, record sizes, diagnostics, signatures apart from qualification, and all test assertions. No compatibility aliases. F-024 and SKIN scope of F-019/F-020/F-022 addressed upon acceptance. Expected 1,837 tests per configuration. GCC syntax checks passed for changed production and inspector translation units; MSVC and PowerShell runtime validation pending. Validation runner defaults to ignored repository-local references, distinguishes missing prerequisites, logs provenance when supplied, provides optional generated cleanup, raw benchmark runs and summary statistics. Existing CLI topology CSVs remain beside ignored input assets. No new benchmark required for this low-risk package; W2.11–12 enhanced gate remains.


## W2.9–10 validation and W2.11–12 implementation

W2.9–10 local validation confirmed 1,837 tests in Debug and Release, 42 passed checks, one expected rejection, zero failures and missing prerequisites, one intentional benchmark skip. W2.11–12 introduces owning M2NativeData and SkinNativeData records and native parsing orchestration used by M2ModelLoader; retains existing partial inspector/export parsing, assembly contract, error context and offsets. Header reuse for manifest-aware loading is preserved. These are supported-record representations, not full native validation. F-006/F-048/F-052 addressed for loader orchestration; W5.3/W7.1 remain; F-062 CLI orchestration remains for W8.10 and F-023 unsupported records remain open. Three additional tests expected, total 1,840 per configuration. GCC syntax checks passed for new parsers and loader; MSVC and runtime validation pending. Apply after acceptance; final W2 review and measured performance documentation still required. Mandatory milestone housekeeping: record validation and individual benchmark evidence, remove validation/generated and latest log using explicit cleanup script, retain references/provenance and committed snapshots, verify Git status before tag.


## M2 closeout — 2026-12-11

W2.1–12 implementation and automated correctness accepted: 1,840 tests in each configuration, both real-asset regressions, 47 successful checks, one expected Waterfall textured rejection, no unexpected failures, skips or missing prerequisites. Statue textured and Waterfall geometry hashes match W2.8 references; committed snapshots unchanged. Final CTest run took 99.88 s Debug and 62.45 s Release (267.18 s overall). User reported direct GoogleTest execution in milliseconds for all four binaries. Direct execution is now the default, with optional CTest isolation; final runner verification remains pending. Historical conditional statements describe package delivery, not current acceptance. Final Blender review, housekeeping, consolidated repository audit and milestone commit/tag remain pending.

Mandatory milestone sequence: validate, review and preserve benchmark evidence, clean generated validation outputs and latest log, retain local reference exports/provenance, create verified condensed working-tree archive, independently audit archive, resolve blockers, commit/push/tag. Do not regenerate snapshots or replace references automatically.

### W2.10 to W2.12 performance

Five independent Release runs per phase, three warmups and twenty measured iterations per operation per run. Mean of run medians and sample standard deviation.

| Asset | Operation | Before mean ± SD (ms) | After mean ± SD (ms) | Change |
|---|---|---:|---:|---:|
| DesolaceRock01 | M2_SKIN_read | 0.166960 ± 0.004553 | 0.170150 ± 0.003839 | +1.91% |
| DesolaceRock01 | M2_SKIN_parse_and_assemble_memory | 0.042270 ± 0.000964 | 0.045780 ± 0.001550 | +8.30% |
| DesolaceRock01 | manifest_aware_load | 0.406060 ± 0.008293 | 0.415870 ± 0.005290 | +2.42% |
| DesolaceRock01 | BLP_read_parse_decode_all_mips | 4.696630 ± 0.126343 | 4.963170 ± 0.313538 | +5.68% |
| DesolaceRock01 | OBJ_MTL_TGA_export | 13.080260 ± 0.291934 | 22.375400 ± 12.836275 | +71.06% |
| DesolaceRock01 | load_and_export | 13.410310 ± 0.327207 | 13.846710 ± 0.214920 | +3.25% |
| SwampSorrowCanopyTree02 | M2_SKIN_read | 0.167870 ± 0.002817 | 0.172360 ± 0.002007 | +2.67% |
| SwampSorrowCanopyTree02 | M2_SKIN_parse_and_assemble_memory | 0.032060 ± 0.000311 | 0.036820 ± 0.004914 | +14.85% |
| SwampSorrowCanopyTree02 | manifest_aware_load | 0.419120 ± 0.013575 | 0.429240 ± 0.004373 | +2.41% |
| SwampSorrowCanopyTree02 | BLP_read_parse_decode_all_mips | 25.401820 ± 0.336477 | 26.655380 ± 0.320508 | +4.93% |
| SwampSorrowCanopyTree02 | OBJ_MTL_TGA_export | 36.323860 ± 0.463854 | 38.323980 ± 0.520520 | +5.51% |
| SwampSorrowCanopyTree02 | load_and_export | 36.869560 ± 0.549584 | 38.659540 ± 0.468699 | +4.85% |

All means increased; rock export +71.06% has high variability (57.37% CV), while combined load/export +3.25%; tree combined +4.85%. Cause not established. Accepted with limitations, no exclusions. Baseline CSV contains summaries only; individual before runs must be preserved locally before cleanup. After raw runs are retained below.

```text
=== Benchmark run 1 of 5 ===
C:\Users\Bobby\Documents\Coding\C++\WoWAssetLibrary\out\build\x64-release\tests\regression\wow_regression_benchmark.exe C:\Users\Bobby\Documents\Coding\C++\WoWAssetLibrary\resources\models\wow.export | C:\Users\Bobby\Documents\Coding\C++\WoWAssetLibrary\tests\regression\baselines
Warm-cache benchmark: 3 warmups, 20 measured iterations per operation

Asset: DesolaceRock01
operation,min_ms,median_ms,mean_ms,max_ms
M2_SKIN_read,0.171200,0.176050,0.183195,0.231600
M2_SKIN_parse_and_assemble_memory,0.044600,0.045650,0.046380,0.050200
manifest_aware_load,0.411900,0.420600,0.420510,0.426500
BLP_read_parse_decode_all_mips,4.451000,4.670100,4.718325,5.095100
OBJ_MTL_TGA_export,12.654500,13.195000,13.617145,18.269000
load_and_export,13.281200,13.931150,14.013475,14.981000

Asset: SwampSorrowCanopyTree02
operation,min_ms,median_ms,mean_ms,max_ms
M2_SKIN_read,0.166900,0.170850,0.170615,0.175800
M2_SKIN_parse_and_assemble_memory,0.044800,0.045600,0.046215,0.050000
manifest_aware_load,0.424000,0.433200,0.434465,0.473600
BLP_read_parse_decode_all_mips,26.050700,26.620750,26.776015,28.800400
OBJ_MTL_TGA_export,36.397800,38.091600,38.115105,39.475400
load_and_export,37.084800,39.056900,39.090125,41.331500
Exit code: 0
[PASS] Benchmark run 1 of 5

=== Benchmark run 2 of 5 ===
C:\Users\Bobby\Documents\Coding\C++\WoWAssetLibrary\out\build\x64-release\tests\regression\wow_regression_benchmark.exe C:\Users\Bobby\Documents\Coding\C++\WoWAssetLibrary\resources\models\wow.export | C:\Users\Bobby\Documents\Coding\C++\WoWAssetLibrary\tests\regression\baselines
Warm-cache benchmark: 3 warmups, 20 measured iterations per operation

Asset: DesolaceRock01
operation,min_ms,median_ms,mean_ms,max_ms
M2_SKIN_read,0.164900,0.167200,0.169735,0.200500
M2_SKIN_parse_and_assemble_memory,0.043300,0.043800,0.044445,0.049500
manifest_aware_load,0.408200,0.413750,0.414250,0.424600
BLP_read_parse_decode_all_mips,4.624000,4.913050,4.928655,5.420100
OBJ_MTL_TGA_export,12.692700,28.816050,35.561855,95.831700
load_and_export,13.095300,13.671600,13.812535,14.626800

Asset: SwampSorrowCanopyTree02
operation,min_ms,median_ms,mean_ms,max_ms
M2_SKIN_read,0.168100,0.171550,0.173760,0.189800
M2_SKIN_parse_and_assemble_memory,0.034500,0.034850,0.035010,0.037800
manifest_aware_load,0.403800,0.428300,0.428375,0.462900
BLP_read_parse_decode_all_mips,25.966900,26.578950,27.017280,36.171500
OBJ_MTL_TGA_export,37.024500,38.760450,45.988385,82.584300
load_and_export,37.020500,39.196450,39.275865,45.623200
Exit code: 0
[PASS] Benchmark run 2 of 5

=== Benchmark run 3 of 5 ===
C:\Users\Bobby\Documents\Coding\C++\WoWAssetLibrary\out\build\x64-release\tests\regression\wow_regression_benchmark.exe C:\Users\Bobby\Documents\Coding\C++\WoWAssetLibrary\resources\models\wow.export | C:\Users\Bobby\Documents\Coding\C++\WoWAssetLibrary\tests\regression\baselines
Warm-cache benchmark: 3 warmups, 20 measured iterations per operation

Asset: DesolaceRock01
operation,min_ms,median_ms,mean_ms,max_ms
M2_SKIN_read,0.167500,0.171750,0.174900,0.230900
M2_SKIN_parse_and_assemble_memory,0.045000,0.045550,0.045770,0.048500
manifest_aware_load,0.403300,0.417450,0.421790,0.475000
BLP_read_parse_decode_all_mips,4.683600,5.488000,5.866225,7.449400
OBJ_MTL_TGA_export,12.921900,13.656650,13.856765,16.272900
load_and_export,13.151400,13.860750,14.995320,23.828400

Asset: SwampSorrowCanopyTree02
operation,min_ms,median_ms,mean_ms,max_ms
M2_SKIN_read,0.167100,0.171200,0.174295,0.206400
M2_SKIN_parse_and_assemble_memory,0.034200,0.034250,0.034495,0.037600
manifest_aware_load,0.410300,0.422350,0.425550,0.454300
BLP_read_parse_decode_all_mips,25.884000,26.604200,26.885075,30.621200
OBJ_MTL_TGA_export,36.378700,38.976300,52.818495,138.960200
load_and_export,36.673100,38.476400,39.030760,44.314300
Exit code: 0
[PASS] Benchmark run 3 of 5

=== Benchmark run 4 of 5 ===
C:\Users\Bobby\Documents\Coding\C++\WoWAssetLibrary\out\build\x64-release\tests\regression\wow_regression_benchmark.exe C:\Users\Bobby\Documents\Coding\C++\WoWAssetLibrary\resources\models\wow.export | C:\Users\Bobby\Documents\Coding\C++\WoWAssetLibrary\tests\regression\baselines
Warm-cache benchmark: 3 warmups, 20 measured iterations per operation

Asset: DesolaceRock01
operation,min_ms,median_ms,mean_ms,max_ms
M2_SKIN_read,0.164400,0.166750,0.169490,0.204600
M2_SKIN_parse_and_assemble_memory,0.044700,0.045750,0.046460,0.051400
manifest_aware_load,0.402100,0.407700,0.409040,0.422200
BLP_read_parse_decode_all_mips,4.625100,4.792100,4.823310,5.067400
OBJ_MTL_TGA_export,13.192800,14.110850,14.193130,15.418000
load_and_export,13.183800,14.153200,14.127440,15.345000

Asset: SwampSorrowCanopyTree02
operation,min_ms,median_ms,mean_ms,max_ms
M2_SKIN_read,0.169400,0.172400,0.174230,0.183100
M2_SKIN_parse_and_assemble_memory,0.034600,0.034850,0.035470,0.045400
manifest_aware_load,0.408000,0.432750,0.436005,0.536400
BLP_read_parse_decode_all_mips,25.929800,27.177000,27.236545,28.040800
OBJ_MTL_TGA_export,36.447000,37.742450,37.783075,39.137600
load_and_export,37.212900,38.042200,38.210380,40.699700
Exit code: 0
[PASS] Benchmark run 4 of 5

=== Benchmark run 5 of 5 ===
C:\Users\Bobby\Documents\Coding\C++\WoWAssetLibrary\out\build\x64-release\tests\regression\wow_regression_benchmark.exe C:\Users\Bobby\Documents\Coding\C++\WoWAssetLibrary\resources\models\wow.export | C:\Users\Bobby\Documents\Coding\C++\WoWAssetLibrary\tests\regression\baselines
Warm-cache benchmark: 3 warmups, 20 measured iterations per operation

Asset: DesolaceRock01
operation,min_ms,median_ms,mean_ms,max_ms
M2_SKIN_read,0.166100,0.169000,0.170910,0.195400
M2_SKIN_parse_and_assemble_memory,0.047600,0.048150,0.049020,0.055700
manifest_aware_load,0.407800,0.419850,0.433425,0.663400
BLP_read_parse_decode_all_mips,4.620300,4.952600,4.963895,5.478500
OBJ_MTL_TGA_export,13.191300,42.098450,43.970435,98.718900
load_and_export,13.067600,13.616850,13.673980,15.966200

Asset: SwampSorrowCanopyTree02
operation,min_ms,median_ms,mean_ms,max_ms
M2_SKIN_read,0.169100,0.175800,0.178225,0.221200
M2_SKIN_parse_and_assemble_memory,0.034300,0.034550,0.034705,0.036500
manifest_aware_load,0.405500,0.429600,0.429565,0.462100
BLP_read_parse_decode_all_mips,25.637500,26.296000,26.770090,32.660600
OBJ_MTL_TGA_export,36.139700,38.049100,38.302090,44.961300
load_and_export,37.062200,38.525750,38.555135,40.105400
Exit code: 0
[PASS] Benchmark run 5 of 5
```


## M2 final acceptance — 2026-12-11

W2.1–W2.12 accepted for milestone closure. Independent static review of the condensed working-tree archive (base commit fc8d0b5133bb7f7c7f5642a9ebc25835dbb41614) confirmed the native format layout, shared BC sizing, BLP classification/ownership, consolidated M2/SKIN parsers, owning native representations and loader delegation. No obsolete native parser paths or direct native-format dependencies on assembly/loaders/exporters/resources were found. Archive integrity and all 295 listed file hashes verified. Local final direct GoogleTest validation: 1,838 unit + 2 integration tests per configuration, 42 successful checks, one expected Waterfall rejection, zero failures or missing prerequisites, one intentional benchmark skip, 5.575 s. Earlier full validation included benchmarks. Statue and Waterfall reference hashes matched; committed snapshots unchanged; all three LOD inspections passed. Final Blender screenshot reviewed for four models (Waterfall geometry only). Performance accepted with previously documented variability; no new timing claims or reruns.

Housekeeping completed locally. Three five-run benchmark sets preserved. Seven legacy OBJ files listed in the evidence manifest were excluded by the original archive filter; present evidence hashes match. The separate archive-script fix addresses this for future archives; local evidence should remain intact. The condensed archive is not a complete standalone build/evidence bundle. No independent MSVC build or Windows PowerShell execution performed. Existing filename-case mismatches remain F-002/W9.10; empty unregistered RegressionSnapshot.cpp remains CMake hygiene F-071/W9.8. The public parseM2NativeData(container, header) overload requires a header parsed from that same container; document/enforce this contract during subsequent ownership/API work. Unsupported native records, Waterfall rendering and LOD assembly semantics remain deferred. Supplementary reference hashes establish preservation since W2.8, not before W2.6. M2 commit/tag pending user execution; W3 is next, with M3 reserved for W5 completion.

## W3.1–W3.4 — Common geometry and asset organization

Conditional acceptance: apply/commit after local validation. Consolidate TextureAddressMode into TextureSamplerState.h and TextureCoordinateSource/TextureTransformSlot into TextureCoordinateBinding.h; retain type names and values. StaticMesh validates finite positions, normals and both UV channels (including unused channels), triangle indices and section ranges. Zero normals, non-unit normals, unrestricted finite UVs, degenerate triangles, overlapping and empty aligned sections remain supported. StaticMesh owns sections; ModelAsset::create accepts name, mesh and batches, validates batch references and retains forwarding section accessors. The rvalue-only withSections operation validates before replacing sections and transfers geometry buffers without copying; failed validation leaves the original unchanged. M2 assembly retains native section validation and error ordering, attaches sections before resolving batches. Exporter defensive checks remain. W5.1 assembly cleanup remains deferred.

Coordinate contract: common M2 geometry preserves parsed XYZ position/normal components, both UV pairs and resolved SKIN triangle order without scaling, normalization, axis swaps or UV flipping. OBJ Native preserves XYZ; YUp maps (x,y,z) to (x,z,-y) for positions and normals; flipV maps (u,v) to (u,1-v). This is a proper rotation (determinant +1), with no winding reversal. The source physical unit, semantic axis directions, handedness, front-face winding convention and UV origin are not independently established by the condensed archive; do not infer them or WMO/ADT conventions. F-036 remains partially addressed pending source/reference evidence.

Expected validation: 1,846 tests per configuration (1,840 + 6); four existing exporter tests migrated to the common validation boundary, existing section rejection tests retained. Seven changed production/tool translation units passed GCC C++20 syntax checks and a standalone common geometry smoke executable passed. Full GoogleTest/MSVC builds, snapshots and real-asset CLI validation pending. No benchmark or snapshot regeneration requested. F-027, F-029 and F-037 addressed conditionally; F-028 W3.3 addressed, W5.1 pending. No new milestone tag.


## W3.5–W3.6 — Resource identity and partial shader contract

Implementation candidate; local validation pending. Package 1 validation and commit reported successful by user. ResourceIdentity uses explicit caller-supplied dataset scope, nonzero numeric ID precedence and exact logical filename fallback. Physical paths and alias resolution remain W6 work. TextureReference retains structural equality. Shader is a common value carried by RenderBatch, populated by M2RenderBatchResolver with coordinate layout, dependency masks, discard and edge fade facts and optional native provenance. RecognizedPartial does not imply complete semantic understanding. Semantic equivalence is conservatively false until complete expressions exist. Native variants remain distinct structurally. F-032 and F-030 remain open for W6 and W3.7/W4 respectively; W3.6 is partial because complete semantic operations are not represented. No preview or material ownership changes yet. Expected three additional runtime tests (1,849 assuming 1,846 accepted baseline); not verified. Expanded CLI, Blender and five-run benchmarks deferred by user until W3.7–W3.9. Existing snapshots must remain unchanged.


### W3.7–W3.8 implementation update

W3.7 introduces value-owned Material in RenderBatch; user reported 1,855 passing tests. W3.8 removes stored effective preview usage from TextureBinding and derives it through PreviewPolicy using authoritative diffuse/discard usage, blend mode and shader discard capability. Native dependency diagnostics and snapshot schema remain unchanged. F-033 remains open for W4.9 shader analysis. Two additional tests are expected (1,857 total); compilation and regression are not independently verified. Expanded regression and five-run benchmarks remain deferred until W3.9.


### W3.9 — Material-indexed batches

W3.8 unit validation reported successful (1,857 tests). W3.9 candidate: ModelAsset owns an immutable material table exposed as a const span. RenderBatch stores sectionIndex and materialIndex; construction validates both references. RenderBatchDraft retains value-owned material for assembly and native diagnostics; createFromDrafts assigns one material per draft in original order, without deduplication. Explicit indexed construction permits shared material entries. textureBindingCount retains per-batch counting semantics. Export and snapshot consistency checks compare section and referenced material against native diagnostics. Snapshot schema and baseline files are unchanged; output equivalence is pending validation. Four new tests are expected (1,861 total). Changed production translation units passed GCC C++20 syntax checks; MSVC builds, unit tests, four-model regression, Blender checks and five-run Release benchmarks remain pending. W3.10 ownership and W3.11 TextureAsset remain open.

## W3 final acceptance — 2026-12-11

This entry supersedes pending validation statements in the preceding W3 implementation history. All eleven numbered packages are implemented and accepted for their intended scope. The final condensed source archive was reviewed against the common asset contracts. No blocking defect was identified in the reviewed scope. E1 automated validation and E2 performance accepted; E3 source audit accepted. E4 local manual confirmation, evidence preservation and commit/push remain pending. No new milestone tag: M3 remains gated on W5.

W3.10: Image, StaticMesh and ModelAsset borrowed accessors require lvalue owners; deleted rvalue overloads prevent direct borrowing from temporary owners. Copies own independent storage; move, assignment and destruction invalidate the borrowing contract. This is not a general lifetime proof for all callers. W3.11: TextureAsset owns a scoped ResourceIdentity and consecutive decoded RGBA8 Image mip levels, including valid partial chains. Construction checks identity, dimensions, pixel count and maximum chain length. No native payload, cache or loader integration is introduced. Six runtime tests and eight compile-time checks are registered through TextureAssetTests.cpp. Common assets have no direct native format includes. Material tables are model-owned; section/material indices are checked; draft conversion preserves order and does not deduplicate. PreviewPolicy derives preview usage without storing it in authoritative bindings. Shader semantics remain partial; semantic equivalence is conservatively false. Native provenance is retained.

Final local validation: 1,865 unit and two integration tests passed in each of Debug and Release; 47 automated checks passed, one expected Waterfall textured-export rejection, zero unexpected failures, skips or missing prerequisites. Committed snapshots unchanged; statue package and Waterfall geometry reference hashes matched. User reported clean rebuild resolved stale-object linker errors without source changes. Validation log records HEAD 974f84e14516acbfb07809ae5c39f11b47dbf4b8 with uncommitted W3.10–11 changes, not the eventual closeout commit. Manual native-record and Blender comparison is required before cleanup; not independently verified here. No independent full MSVC build was performed during this audit.

W3 dispositions: F-015 resolved for scheduled W1.4/W3.10 scope; F-027, F-029, F-035 and F-037 resolved for scheduled scope. F-028 W3.3 resolved, W5.1 open. F-030 common representation established, complete semantics W4.6–10 open. F-031 model material ownership established, deduplication W5.5 open. F-032 scoped identity established, canonical alias resolution W6.2 open. F-033 preview policy separated, shader analysis W4.9 open. F-036 remains partial: physical units, semantic axes, handedness, front-face and UV origin require evidence. F-034 and F-038 remain open. Other findings unchanged.

Final W3 Release benchmark: five independent warm-cache runs, three warmups and 20 measured iterations per operation per run; mean of run medians and sample standard deviation (ms). No exclusions.

| Asset | Operation | Mean median | Sample SD |
|---|---|---:|---:|
| DesolaceRock01 | M2_SKIN_read | 0.17677 | 0.01901853 |
| DesolaceRock01 | M2_SKIN_parse_and_assemble_memory | 0.04498 | 0.00711588 |
| DesolaceRock01 | manifest_aware_load | 0.40719 | 0.00792389 |
| DesolaceRock01 | BLP_read_parse_decode_all_mips | 4.71092 | 0.08158703 |
| DesolaceRock01 | OBJ_MTL_TGA_export | 13.24417 | 0.09958219 |
| DesolaceRock01 | load_and_export | 13.82907 | 0.37802108 |
| SwampSorrowCanopyTree02 | M2_SKIN_read | 0.17151 | 0.00307234 |
| SwampSorrowCanopyTree02 | M2_SKIN_parse_and_assemble_memory | 0.03522 | 0.00509087 |
| SwampSorrowCanopyTree02 | manifest_aware_load | 0.42702 | 0.01153205 |
| SwampSorrowCanopyTree02 | BLP_read_parse_decode_all_mips | 26.15364 | 0.40275939 |
| SwampSorrowCanopyTree02 | OBJ_MTL_TGA_export | 37.40197 | 1.00011702 |
| SwampSorrowCanopyTree02 | load_and_export | 37.68403 | 0.82230090 |

Accepted as next baseline. Compared with W3.9, end-to-end rock +0.77%, tree -1.27%; no blocking performance regression identified.


## W4.1 — Establish rendering module

Implementation candidate; acceptance conditional on local validation. Move the native M2 shader selection, names, pixel traits/dependencies and vertex coordinate interpretation families into `wow::rendering::m2`, mirrored under include, src and tests. Migrate consumers and CMake registrations; retain the single wow::assets target. No shader table values, native flags, common contracts, preview policy, resolution predicates or snapshot schema intentionally change. Material, texture and render-batch resolvers remain in assembly temporarily for W4.5–8; F-038 remains open. Existing exporter/inspector native diagnostic dependencies are transitional. Expected 1,867 tests per configuration (1,865 unit plus two integration); no new runtime cases, existing mapping tests relocated. Full MSVC builds, four-model validation and benchmark acceptance pending. Compare against accepted final W3 baseline; do not regenerate snapshots. No milestone tag.


## W4.2–W4.4 — Shader catalog consolidation (candidate)

W4.1 committed; user reported Debug tests passing after correcting future ZIP timestamps. Release, snapshots and benchmarks were deferred, not verified. W3 remains the accepted performance baseline. This candidate centralizes enum IDs, names and recognition in per-stage catalogs; existing typed trait and coordinate tables retain their values and compile-time index validation. Selection table entries are checked at compile time. Native bit decoding and fallback behavior remain unchanged. F-039/F-041 are partially addressed: trait/layout payloads remain separate typed tables, rather than a single combined row definition. F-040 centralized recognition candidate. No semantic completeness or equivalence is claimed. One additional runtime test expected: 1,868 total per configuration. Full local validation pending; preserve snapshots and four-model reference outputs, including expected Waterfall rejection. No new milestone.


## W4.2–W4.4 — Metadata consolidation follow-up

The user reported the new recognition test was discovered after a clean build (1,868 expected total); the earlier validation may have used stale binaries. Full rebuilt validation remains to be confirmed. This follow-up moves all 37 pixel trait payloads and 19 vertex coordinate payloads into their respective existing catalog rows, generating the typed resolver tables from the same rows as identifiers and names. Existing payload values, fallback behavior and compile-time checks are retained. F-039/F-041 consolidation is implemented for the scheduled shader catalog scope, conditional on local validation; F-040 remains implemented pending acceptance. No new semantic claims or runtime tests; existing exhaustive mapping tests retained. Expected 1,868 tests per configuration. Preserve snapshots and expected Waterfall rejection; compare five-run Release benchmarks against accepted W3 baseline. No milestone tag.


## W4.5–W4.6 — Rendering interpretation candidate

W4.2–W4.4 metadata consolidation accepted by user after Debug validation and committed; baseline 1,868 tests. Release and full validation deferred to W4 exit under revised workflow. Material and texture native flag interpretation and their resolved records move to rendering/m2; no flag values or unknown-bit handling change. M2CommonShaderResolver owns the existing common Shader projection, preserving provenance and partial/unresolved knowledge; no complete expression or semantic equivalence is asserted. Assembly retains batch orchestration pending W4.7–8. F-042 implementation candidate; F-030 and F-038 remain open for remaining scope. Expected Debug total 1,870; pending local validation. W3 remains accepted performance baseline; snapshots unchanged by design, verification deferred.


## W4.7–W4.8 — Texture binding and material projection

W4.5–W4.6 accepted and committed following user-reported Debug validation. W4.7–W4.8 candidate relocates M2TextureBindingResolver, M2TextureBindingResolution and ResolvedM2TextureBinding to rendering/m2, preserving existing interpretation and diagnostics. M2CommonMaterialResolver projects material state, common shader and ordered texture bindings without geometry dependencies. Assembly retains section association, native batch validation and orchestration. F-038 and F-043 advanced; remaining W4 analysis/status and W5 integration scope stays open. F-030 and F-044 remain open. Expected Debug total 1,872 (+2), pending local validation. Release, regression and benchmarks deferred to W4 exit; W3 remains accepted performance baseline. No intentional semantic or snapshot changes.


## W4.9–W4.10 — Analysis and resolution candidate

W4.7–8 accepted and committed after user-reported Debug tests. Common ShaderAnalysis derives calculation and preview dependencies from known facts; native preview dependency analysis delegates to it. Structural equality remains provenance-sensitive and semantic equivalence remains false. Explicit rendering/binding metadata predicates preserve existing compatibility results; complete shader semantics are not asserted. F-033 and F-047 advanced; F-030 remains partial and F-044 remains open for retained diagnostic aggregates and later diagnostic ownership review. No intentional output or snapshot changes. Expected 1,874 Debug tests (+2); local validation pending. W4 exit requires Debug and Release tests, RunValidation.ps1, four-model regression, expected Waterfall rejection, five-run comparison against W3, and architectural audit. No new milestone tag.

## W4 final acceptance — 2026-12-11

Static audit of condensed archive at `845cdd6d09b659257ca317756fa8f3c4ec64014d`: all 339 manifest hashes verified. Both committed regression JSON snapshots match the preceding W3 condensed archive byte-for-byte. Rendering has eight registered production and twelve registered test translation units; no direct rendering includes of assembly, resources or exporters, or obsolete assembly resolver includes found in the inspected source trees. The 37 pixel and 19 vertex catalog rows centralize identifiers and metadata. Common shader/material projection is geometry-independent; assembly retains reference validation and orchestration. ShaderAnalysis derives known calculation and preview facts; structural equality preserves provenance, and complete semantics and semantic equivalence remain unsupported. Metadata predicates retain compatibility wrappers.

User reports successful Debug/Release tests, validation script execution and visual checks of all four reference assets in Blender. Expected final count is 1,874 per configuration; exact final counts, individual CLI outcomes and validation summary were not supplied for independent verification. No independent MSVC build or runtime execution performed. No snapshot regeneration. W4 implementation accepted for scheduled refactoring scope; final documentation and cleanup remain local actions. M3 tag remains reserved for W5 completion.

Finding dispositions: F-033, F-038–42 and F-047 resolved for scheduled W4 scope. F-043 rendering projection resolved; W5.4 integration remains. F-030 partial: complete shader expressions are future functionality, not inferred from recognition. F-044 partial: native/common dependency aggregation and stored all/effective-preview diagnostic masks remain; review during W5.7–8 optional diagnostics and retained-copy reduction. Existing diagnostic consumers and compatibility wrappers remain transitional. Other findings unchanged.

Validation policy superseding earlier prospective requirements: normalize delivered non-Markdown source/build file timestamps per package; run full Debug tests per package. At each workstream exit run Debug and Release tests, automated regression and four-reference-asset checks, Blender review, architectural audit and documentation reconciliation. Use `validation/RunValidation.ps1 -SkipBenchmarks` for routine workstream acceptance. Routine five-run benchmarks are deferred by user; retain existing infrastructure and historical W3 accepted performance baseline. Revisit on material slowdown, algorithmic/resource-management risk or representative post-refactor workloads. No new performance acceptance or timing claims. Cleanup must preserve successful validation evidence; explicit benchmark waiver permits cleanup without a complete benchmark set but never permits partial benchmark artifacts or failed runs. Cleanup script change is a local validation candidate, not independently executed.

## W5.1–W5.3 — Geometry and cohesive native inputs

Conditional implementation record: apply after local Debug acceptance. Complete model geometry reconstruction is orchestrated by M2MeshAssembler::assembleSectioned, retaining geometry-first validation, section-specific error context and zero-copy section attachment. The geometry-only assembler and section helper remain for inspector compatibility. Direct lookup into validated SKIN topology populates the final uint32 index vector without a temporary uint16 vector; native inspector resolution remains available. M2ModelAssemblyInput borrows M2NativeData and SkinNativeData plus container texture IDs; loader and test consumers migrate. No native parsing, material interpretation or output ordering changes. F-028, F-046 and F-048 addressed for scheduled W5 scope, conditional on acceptance. Expected Debug count 1,876 (+2); not independently verified. Release, full regression and visual validation deferred to W5 exit; no routine benchmarks or snapshot regeneration. M3 remains reserved for W5 completion.


## W5.4–W5.5 — Rendering integration and conservative material sharing

W5.1–3 accepted, committed and pushed per user report; expected baseline 1,876. W5.4–5 candidate moves batch material interpretation orchestration into M2CommonMaterialResolver::resolveBatch; assembly retains native section/material reference validation and error context. User approved conservative structural sharing, not semantic equivalence. Assembly builds the common material table in first-occurrence order, sharing only resolved, structurally equal materials with matching shader provenance, native material records, resolved texture binding records and native texture unit fields (except section and native material index). Unresolved batches remain separate. Native batch diagnostics and per-batch binding counts remain intact. Linear search is intentional for now; no performance claim. F-031 and F-043 addressed for scheduled scope pending validation; F-030 and F-044 remain partial. W5.6–8 remain open. Three additional tests expected, total 1,879; changed production translation units pass GCC C++20 syntax checks; MSVC and runtime tests pending. Material table size/indices may intentionally change; per-batch output and regression snapshots expected unchanged, not verified. No snapshot regeneration. Release, regression and Blender checks deferred to W5 exit; no routine benchmarks.

## W5.6 — Authoritative common model

W5.4–5 accepted per user report (all tests passing; expected baseline 1,879). W5.6 candidate separates transient M2RenderBatchDraft from retained ResolvedM2RenderBatch diagnostics. ModelAsset exclusively owns reconstructed common materials and indexed batches; first-occurrence materials move into the table. Inspector, OBJ compatibility validation and regression capture read common material data from ModelAsset. Native section/index and material-state consistency checks remain; duplicate common-material comparison is removed because there is no retained common draft. Native exporter policy remains temporary until W7.9. F-034 and F-045 remain partial pending W5.7–8 and later scheduled work; F-044 remains partial. F-030 remains partial. Existing tests migrated, compile-time assertions added; expected count unchanged at 1,879. Production assembler, resolver, exporter and inspector syntax checked with GCC C++20. MSVC build, unit tests and runtime regression not independently verified. No snapshot schema or baseline changes intended; Release, regression and Blender deferred to W5 exit. No routine benchmarks.

### W5.7–W5.8 candidate

W5.6 accepted per user report. W5.7–8 candidate adds M2ModelAssembler::assembleAsset, returning only ModelAsset through the same reconstruction and validation implementation; full assemble remains the compatibility path for inspector, loader, exporter and regression consumers. Asset-only assembly avoids retaining the native header, submeshes, material/texture tables, lookup, file IDs and batch diagnostics; transient native metadata remains necessary for conservative sharing. Retained binding diagnostics no longer store all/effective-preview dependency aggregates; regression capture derives these from retained pixel traits and material blend mode with the original recognition guard. Undeclared masks and native binding records remain for compatibility; F-034/F-045 remain partial for W7.9/W9.1 and F-044 remains partial for residual diagnostic/native-common duplication. F-026 assembly retention scope addressed by the asset-only path; existing owned container parsing retained. F-030 remains partial. No snapshot regeneration or shader semantic change intended. Two additional tests expected (1,881 total); local MSVC and runtime validation pending. W5 exit requires Debug and Release suites, RunValidation.ps1 -SkipBenchmarks, unchanged snapshots, four reference models including expected Waterfall rejection, Blender verification and final audit before M3. No routine benchmarks.

## W5 exit audit — M3 acceptance

The final condensed archive identifies branch `feature/refactor`, clean source revision `fe6d4df29bd619302b9ffc8e2acba38428c9c0c3`. All 357 manifest-listed file hashes matched. Both committed regression baseline JSON files are byte-identical to the W4 condensed archive. User reports successful final validation and indicates Debug, Release, regression, four-reference-asset and Blender checks complete. Expected final count is 1,881 per configuration; current W5 validation log and exact counts were not supplied, so runtime results are user-reported, not independently verified. Routine benchmarks intentionally deferred; no new performance claims.

Source audit: complete geometry orchestration, direct validated topology lookup, cohesive borrowed native inputs, rendering-owned batch interpretation, deterministic first-occurrence conservative material sharing, authoritative common model ownership and asset-only reconstruction are present. Retained diagnostics no longer own common drafts or all/effective-preview dependency aggregates. Existing diagnostic-enabled loader/exporter paths remain transitional. No blocking defect identified in reviewed W5 scope. F-026, F-028, F-031, F-043, F-046 and F-048 resolved for scheduled scope; F-030 remains partial (complete shader expressions), F-034/F-045 remain partial (W7.9/W9.1 compatibility migration), F-044 remains partial (residual dependency duplication; review at W9.1). Linear material lookup remains a known quadratic worst-case tradeoff; no benchmark required absent evidence of significant slowdown.

W5 implementation and source audit accepted for scheduled scope. Preserve final validation evidence with `ClearValidationArtifacts.ps1 -Milestone M3 -AllowNoBenchmarks`, review exact counts and expected Waterfall rejection, commit documentation/evidence and create `refactor-common-assets` only after local confirmation. Archive label M5 is a workstream label, not evidence of a formal Git milestone. W6 is next.


## W6.1–W6.4 implementation candidate

Module renamed to `wow::resource_management` (source, headers, tests and consumers); top-level resource data unchanged. Each index has an explicit logical dataset (default `wow.export` for existing consumers). Numeric identity wins; exact manifest-relative aliases resolve within that dataset; unknown filenames remain logical fallback identities. Physical paths retain existing absolute lexical normalization, without case folding or symlink resolution. Batch registration journals new forward/reverse entries and aliases, rolling back on errors and exceptions without copying the index. Primary M2 registration joins dependency registration when the actual model path is supplied; manifest-only inspection remains unchanged. Primary model aliases are not inferred from physical paths. F-032/F-050/F-051/F-055 implementation candidates pending validation; W6.5–W6.10 and unrelated findings remain open. Expected 1,884 tests (three new tests), not verified on Windows. Debug full suite required; Release, snapshots, four-model visual validation deferred to W6 exit. Benchmarks intentionally deferred.


## W6.5–W6.8 implementation checkpoint

W6.1–W6.4 accepted by user following local validation and commit. W6.5–W6.8 candidate: move-only BinaryResource transfers vector storage from BinaryFile to owning parsers without copying. ResourceProvider exposes synchronous identity-based acquisition; FilesystemResourceProvider canonicalizes identities through a shared const index, resolves regular files and returns owning bytes. Explicit path acquisition remains available for existing path-based consumers. Manifest-aware loading accepts an optional caller-owned mutable index and returns shared const ownership; default calls create an isolated index. Registration is atomic, but successful registration remains visible even if subsequent parsing fails. No concurrent mutation is supported. Existing diagnostic assembly remains intact. F-005 partially addressed; cache and loading-context work remain W6.9/W7. F-056/F-061 remain open. Expected four additional tests; full Debug validation pending. Release, regression and visual checks deferred to W6 exit; routine benchmarks deferred. No new milestone tag.


## W6.9–W6.10 implementation checkpoint

W6.5–W6.8 accepted by user after Debug validation and commit. Candidate adds caller-owned immutable caches: registered canonical numeric identity for decoded complete texture chains, and normalized model/manifest/root request tuple for diagnostic model results within one shared index session. The model request tuple deliberately preserves manifest provenance; canonical model identity reuse across distinct manifests remains outstanding. Clear caches before changing source files or index registrations; no automatic invalidation, eviction or concurrent access. Failures are not cached and existing shared handles survive clearing. Existing exporters remain on their prior acquisition path pending W7/W8 integration. Central numeric/filename comparison is shared by ResourceIdentity and OBJ material mapping; structural equality is unchanged. F-005/F-056/F-061 remain partial pending integration and validation. Four new tests expected (1,892 if prior baseline was 1,888); full Debug/Release, regression and visual validation pending. Routine benchmarks deferred. W6 acceptance and milestone decision pending final audit.


## W6.9–W6.10 corrective implementation checkpoint

The user confirmed 1,892 passing Debug tests for the initial candidate. This follow-up keys diagnostic model cache entries by dataset, primary FileDataID, normalized manifest path and export root. Registered aliases resolve through the shared index; conflicting model paths and mismatched manifest IDs are rejected. Distinct manifest provenance deliberately remains distinct. Manifest metadata is read on lookup; reconstruction is skipped on a hit. Caches are session-owned, single-threaded and require explicit clearing before source or index changes. Existing handles survive clearing. Manifest dependency membership now uses the shared numeric identity comparison; structural record equality and index consistency checks remain unchanged. One opt-in real-asset integration test exercises model alias reuse, texture alias reuse, invalidation and retained handles. Expected count 1,893 if integration tests are enabled as in the previous baseline; otherwise no change. GCC syntax checks of changed production code passed using local case-compatible header aliases; Windows build and real-asset execution pending. F-005/F-056/F-061 retain downstream W7/W8 responsibilities. W6.9/W6.10 acceptance remains conditional on Debug/Release, regression and visual verification; no new milestone tag or benchmark result claimed.


## W6 final acceptance — 2026-12-11

W6.1–W6.10 accepted for scheduled scope. User confirmed 1,893 passing tests in Debug and Release and correct Blender appearance for all four reference exports. ValidationResults(6).log records 42 passed checks, one expected failure (Waterfall textured export), zero unexpected failures, one intentional skip (benchmarks), zero missing prerequisites, unchanged committed snapshots and successful whitespace checks. Run duration 34.026 seconds; run ID 20261211-210542-09db6ff8. These are user-run results, not independently executed Windows tests. Earlier candidate checkpoints are historical and superseded by this acceptance. F-005/F-056/F-061 retain downstream W7/W8 responsibilities; cache lifetime and manifest provenance policies remain unchanged. No new performance baseline or commit hash is claimed. Formal M4 and tag refactor-resource-loading remain reserved for W7 completion. W7 is next.


### W7.1–W7.2 candidate

Source-independent parsed M2 loading is exposed without friendship; callers must supply the header parsed from the same container. Native primary SKIN selection and ordered physical TXID discovery are separated from manifest membership checks. Zero TXID slots remain unresolved; duplicate IDs retain slot provenance. Existing diagnostic contexts and single-pass header parsing are retained. F-006/F-052 W7.1 scope addressed in candidate; F-053 native selection scope addressed, W7.7 remains. F-005/F-056/F-061 remain open. Three additional tests expected (1,896 total); Debug validation pending, Release/regression/visual checks deferred to W7 exit. No benchmark or commit claimed.


### W7.3–W7.4 candidate

W7.1–W7.2 Debug validation passed per user report. TextureLoader owns BLP acquisition, parsing and complete mip decoding; TextureCache delegates reconstruction. AssetLoadingContext owns a shared index, provider and texture cache; manifest-aware loading accepts a session while preserving the legacy overload. Custom providers must match the index dataset. F-005/F-056 partially addressed; model cache session integration and cross-model reuse remain W7.8, exporter migration remains W8; F-061 remains open. Three additional tests expected (1,899 assuming prior expected count); local Debug validation pending. Release/regression/visual validation deferred to W7 exit. No benchmark or commit claimed.


### W7.5–W7.7 implementation candidate

W7.3–W7.4 accepted by user after Debug validation and commit. Source-specific manifest records, parser and model adapter now reside under sources/wowexport; legacy type namespaces retained with source namespace aliases. Consumers use exact-case paths. Cached model reconstruction consumes the already parsed manifest rather than reading it again. Category membership is indexed independently for textures, primary SKINs and LOD SKINs, preserving diagnostic ordering and permissive missing unused physical files. F-053/F-054 candidate addressed; F-005/F-056/F-061 downstream scope remains. Two new tests expected (1,901 assuming 1,899 prior). Debug validation pending; Release, regression and Blender deferred to W7 exit; benchmarks deferred. No commit or runtime result claimed.


### W7.8–W7.9 candidate

W7.5–W7.7 accepted per user report. CachedModelLoader now retains a loading context and exposes its shared texture cache; clearing the session clears both caches, with existing immutable handles surviving. Common-only M2 loading delegates to asset-only assembly without retaining diagnostics. Existing source adapter diagnostic results remain for compatibility; common-only source acquisition and exporter migration remain follow-up scope. F-005 session scope addressed in candidate; F-056 reusable loading available, W8 consumer migration remains; F-061 W8.3 remains. F-045 common native loading scope addressed, compatibility migration remains. One additional unit test expected (1,902 total if prior count 1,901); existing integration test migrated to session cache. Full Windows Debug/Release, regression and visual validation pending. No benchmark or commit claimed. Roadmap checkmarks represent candidate implementation, not final acceptance.


### W7 final corrective candidate (G1–G3)

User reported successful W7.8–W7.9 validation and marked Debug, Release, regression and four visual checks complete. Final audit identified cross-model texture reuse coverage, source-level common-only loading and redundant cached-loader index ownership. Candidate adds a deterministic two-model shared-texture test, common-only source result with manifest/index/path provenance and shared acquisition/validation implementation, plus context-only index access with explicit null-index rejection preserved. Diagnostic compatibility remains. Four additional tests expected (1,906 if prior count was 1,902). Final Debug/Release, regression and visual validation pending for this correction; no snapshot changes intended. F-005, F-006, F-052–054 and F-057 candidate resolved for scheduled scope; F-045 W7 scope addressed, W9.1 remains; F-056 loading infrastructure addressed, W8 consumer migration remains; F-061 W8.3 remains. No benchmark, commit or milestone tag claimed.


## W7 final acceptance — 2026-12-11

W7.1–W7.9 and final corrections G1–G3 accepted following user-reported successful Debug and Release tests, full validation without benchmarks, unchanged regression snapshots and visual verification of all four reference assets. Accepted test count: 1,906 in each configuration (13 above W6), based on the user-confirmed checklist. Three existing real-asset integration tests remain in the baseline. Waterfall textured-export rejection remains expected. No new validation log, run identifier, check totals, timings or benchmark measurements were supplied for this acceptance; Windows tests were not independently executed here.

The loading exit gate is accepted: parsed native inputs are reused during uncached reconstruction and common assets own their data. The shared acquisition path supports diagnostic and common-only source results with provenance. Cross-model decoded texture reuse and explicit invalidation are covered by the accepted corrective tests. CachedModelLoader accesses the index through its context; legacy null-index rejection is preserved. Cache state remains caller-owned and single-threaded. Internal include casing was checked during the audit; a full cross-platform build is not claimed.

F-005, F-006, F-052–054 and F-057 are resolved for scheduled scope. F-045 common-only loading scope is resolved; W9.1 compatibility cleanup remains. F-056 loading infrastructure is resolved; W8.4 consumer migration remains. F-061 shared texture infrastructure is resolved; W8.3 material mapping remains. F-034 residual diagnostic cleanup remains W9.1. Historical candidate records above are superseded for W7 acceptance.

M4 is ready for final documentation commit, push and annotated tag `refactor-resource-loading`; these Git operations and validation artifact cleanup are not yet confirmed. W8 — Exporters and inspector is next. Routine benchmarks remain deferred.


## W8.1–W8.2 — Independent OBJ/MTL writer contracts and format ownership

Conditional acceptance: apply after successful local Debug validation. Move OBJ/MTL writers and their format-specific mapping records to `formats/obj` and namespace `wow::formats::obj`. Writers depend on common assets and format-owned records, not exporter orchestration. Migrate all consumers and CMake; retain material mapper and package orchestration in exporters. Existing serialization algorithms and assertions are preserved. Pure writer tests move with the format; mapper/writer integration tests remain in exporters. F-003 remains open pending W8.3–5; F-004/F-056/F-061 and other W8 findings remain unchanged. Expected test count 1,906; no new runtime tests or snapshot changes. Windows Debug validation pending; Release, regression and visual checks deferred to W8 exit. No benchmark or commit claimed.

Static verification: GCC C++20 syntax checks passed for both writers, all three exporter implementation files and both inspector export consumers. Full MSVC and runtime tests remain pending.

## W8.3–W8.5 — Common model export and reusable texture acquisition

**Validation status:** W8.1–W8.2 accepted and committed per user report. W8.3–W8.4 incremental changes were applied and validated by the user (1,929 passing Debug tests, including the six new material mapping tests and seven texture-export integration tests). W8.5 was subsequently accepted: user confirmed 1,936 passing Debug tests (+7) and confirmed commit and push. The Windows GoogleTest count is user-reported, not independently executed here. W8 workstream Release/regression/visual checks remain pending.

The public `ObjModelExporter::exportModel` now takes `const assets::ModelAsset&`, a caller-owned `loaders::AssetLoadingContext&`, destination and options. The primary exporter includes no native M2 or assembly diagnostic headers. It passes the session index into `ObjMaterialMapper` for registered filename alias canonicalization and passes the same session into `ObjTextureExporter`, reusing immutable decoded textures across packages. Base-only decoding and optional original source-byte metadata remain as established by W8.4; complete chains satisfy base requests. Upgrading a partial chain currently reacquires/decodes the full chain, retaining both cache entries until explicit clearing. The original texture-export index overload remains a compatibility interface for legacy tests/callers, not the primary model export path.

To preserve conservative rendering rejection without retaining native diagnostic records, `Shader::simpleTextureShading` records a narrowly recognized, source-independent shading classification (Unknown/Opaque/Modulate). `M2CommonShaderResolver` projects this fact only for the previous supported single-texture Diffuse_T1 combinations. `RenderBatch` and `RenderBatchDraft` carry material-layer and rendering-metadata-resolution facts; M2 reconstruction populates both and common-only and diagnostic assembly preserve them. Unknown/default resolution and unknown shading are rejected by textured export. These facts do not establish complete shader semantics or semantic equivalence. The existing material mapper still enforces section coverage, UV0, address modes, depth configuration, channel usage and supported blend modes. Geometry-only serialization is unaffected.

Native diagnostic consistency checks formerly embedded in the exporter move intact into the explicit `exporters/m2/M2ObjExportCompatibility` adapter. The inspector retains its diagnostic-enabled load and existing native report and calls this compatibility check before common export. Native consistency tests exercise the adapter; normal model export and regression capture use the common exporter. The diagnostic adapter and remaining compatibility surfaces are retained for W9.1 review, not needed by common-only consumers. The common-only path uses source-neutral diagnostic wording; the inspector retains the original native validation wording. When several independent invalid conditions coexist, the inspector now evaluates native compatibility before the common exporter's option validation; this can change which error is reported first. No success-output change is intended. W8.10–W8.12 inspector orchestration/presentation and W9.1 residual diagnostic cleanup remain open.

Seven new exporter tests cover common-only success, unresolved shader rejection, recognized but unsupported shader rejection, nonzero material-layer rejection, unknown native material flags, shared acquisition across distinct opaque/masked models with identical texture output, and canonical filename alias export. Existing common-only/diagnostic assembly equivalence test now compares complete batch records. Existing native diagnostic rejection tests are retained. No additional test translation unit or test CMake change is required. Production CMake registers the compatibility adapter. No serialization algorithms, snapshot schema, accepted snapshot files or reference assets are modified.

Independent checks for this candidate: GCC 14.2 C++20 syntax checks passed for changed production units, inspector caller, regression snapshot caller and benchmark caller. A separately linked GCC smoke executable compiled 50 library translation units (excluding source-adapter translation units) and exercised fixture-based common-only opaque/masked exports, canonical alias export, native diagnostic validation, common/full metadata equality, single provider acquisition across exports, source-byte metadata, identical TGA bytes, and no-write rejection of unresolved shaders, recognized edge-fade shading, nonzero layers and unknown native flags. The smoke executable passed. This is not execution of the Windows/MSVC GoogleTest suite or real-asset regression. Debug suite and whitespace check remain the package acceptance gate; Release, committed snapshot comparisons, four-model Blender verification and expected Waterfall textured rejection remain W8 exit requirements. The benchmark caller uses the new common-only load/export path for the combined measurement and fresh contexts for cold export measurements; historical numbers are not remeasured or treated as a new baseline. Routine benchmarks remain deferred until final refactor acceptance. No commit hash or benchmark result is claimed.

F-003/F-004/F-056/F-061 are addressed for their W8.3–W8.5 scope, conditional on validation; the explicitly isolated native compatibility adapter and F-045/F-034 diagnostic follow-on remain W9.1. F-030 complete shader semantics remains future work. F-058–F-065 and W8.6–W8.12 are unchanged. The W8 final architectural audit will verify the resolved scope before closure.

## W8.6–W8.9 — Export validation, single serialization, package publication and contracts

**Acceptance status:** W8.3–W8.5 accepted, committed and pushed per user report (1,936 passing Debug tests). W8.6–W8.9 is a candidate implementation; apply and commit only after local Debug validation. Eleven additional test cases are expected (nine new TEST/TEST_F cases and two extra parameterized cases; expected total 1,947). Roadmap checkmarks denote candidate implementation, not independently verified Windows results. No new test translation units or CMake registrations are necessary.

- W8.6 / F-058: `formats/obj/ObjTokenValidation.h` centralizes ASCII token, filename, relative-path and package-stem checks. OBJ and MTL material names share token rules; OBJ material library filenames, MTL texture paths, and physical TGA paths use portable filename components. The texture exporter retains its `.tga` requirement, resource checks, case-insensitive destination-conflict rules and filesystem preflight. This deliberately rejects additional unsafe/ambiguous path inputs (leading hyphens, trailing dots, reserved Windows device names) at the format boundary. Valid generated paths and material names are unchanged. This is not a security sandbox; standalone texture export retains its existing filesystem behavior.
- W8.7 / F-059: public `ObjWriter::validate` and `MtlWriter::validate` call the same checks as their writer overloads without producing text or touching the filesystem. Model preflight no longer serializes complete OBJ/MTL text to throwaway streams; each file is serialized once. Writers retain their own validation and existing formatting/buffering. Validation may run twice by design; no prevalidated public bypass is introduced. Geometry-only writing is unchanged.
- W8.8 / F-060: model export reserves a uniquely named sibling staging directory with exclusive directory creation, writes textures, MTL and OBJ in order, then publishes using a same-parent rename. Report paths are rebased to the final destination. The original absent/empty destination is not modified during staging; failures discard owned staged files, preserving the original error code and adding cleanup failure context if necessary. Publication rechecks that an existing destination is empty and not a symlink; an existing nonempty destination is not intentionally replaced. Successful publication into an existing empty directory replaces that directory (including its metadata); a failed rename attempts to restore an empty directory if one was removed. Caller must exclusively own destination and staging parent during export. This is not a crash-durable or concurrent-writer transaction; process termination or denied cleanup may leave a staging directory, and newly created ancestor directories may remain after failure. Diagnostic I/O errors may include a staging path. Shared decoded cache entries successfully acquired during a failed export remain reusable. Standalone texture-only export retains its direct-write semantics.
- W8.9: `ObjWriteOptions.h` owns geometry serialization options independent of writer declarations; `ObjExportOptions.h` owns package options and `ObjExportReport.h` consolidates model/texture reports with existing type names and member layout. Old three exporter contract header paths are obsolete and removed; consumers use the new exact-case paths. No CLI flags, successful report fields, model-export signature or native compatibility boundary changes.

Added tests cover validation/write rejection parity, unsafe library/texture names, late second-texture failure with retry, preservation of an existing empty destination, publication conflict with sentinel preservation, final OBJ writer failure and final report paths. Two existing parameterized texture-export path rejection cases are added. Existing tests and regression snapshots are retained.

Independent checks: GCC 14.2 C++20 compiled all 50 library translation units not requiring the external JSON dependency; syntax checks passed for inspector ModelObjExporter, regression SnapshotCapture and BenchmarkMain. A linked standalone fixture smoke passed validation/write parity, portable path rejection, byte-identical direct writer vs package text, final paths, late texture and final OBJ failure cleanup, retry, publication conflict, and cache behavior. The prior W8.5 smoke also passed against the new library. Comparing fixture-based opaque and masked packages produced by the prior W8.5 build and this candidate yielded byte-identical OBJ, MTL and TGA files (six files). These are not full GoogleTest, Windows/MSVC, real-asset snapshot or Blender validation. Release, RunValidation.ps1 -SkipBenchmarks, snapshot equivalence and four-model visual validation including expected Waterfall rejection remain W8 exit requirements. No new benchmark or commit hash is claimed.

F-058–F-060 are candidate resolved for scheduled scope. F-003/F-004/F-056/F-061 W8.3–W8.5 scope accepted; F-062–F-065 and W8.10–W8.12 remain open. F-034/F-045 residual compatibility cleanup remains W9.1. Routine benchmarks remain deferred. No new milestone tag is required for this intermediate package.


## W8.10–W8.11 — Inspector workflows and CLI

W8.6–W8.9 accepted and pushed per user; 1,947 Debug tests passing. Candidate W8.10–W8.11: staged native parsing helpers shared by inspector and geometry export retain partial validation and original error stages; full model loading remains unchanged. BLP supported format labels use shared classification; unsupported labels retain presentation fallback. CLI argument parsing is independently testable; default BLP inspection moves out of main. F-062/F-063/F-065 candidate addressed; F-064 and W8.12 remain open. Five new tests expected, total 1,952. Windows build and runtime tests pending; no benchmark measurements.


## W8.12 — Diagnostic formatting

W8.10–W8.11 accepted and committed per user; expected baseline 1,952 Debug tests. Shared inspector-local stream formatter consolidates structured core errors across seven consumers, preserving legacy labels, ordering, optional offsets and hexadecimal presentation. Stage headings and simple operation-specific messages remain at call sites. F-064 candidate resolved; F-034 remains W9.1. Two additional tests expected (1,954 total). W8 exit requires Debug and Release tests, regression and CLI validation, four reference asset visual checks, and architectural audit. Routine benchmarks deferred. No Windows test results or new commit recorded yet.

## W8 final acceptance

W8.1–W8.12 accepted for scheduled scope. User reported all local validations passed (Debug and Release, expected 1,954 tests per configuration, regression/CLI and four reference asset visual checks including expected Waterfall textured rejection). Exact log totals and tested revision were not independently inspected. Condensed source archive identifies commit 2f4f994e6a80b8597876884ba97cbd03a9bd6322; all 401 manifest file hashes verified. Targeted source audit confirmed independent format writers, common ModelAsset export with caller-owned context, canonical texture mapping and shared texture loading, validation-only preflight, staged package publication, consolidated contracts, inspector parsing/CLI helpers and shared diagnostics. No blocking defect identified in reviewed scope. F-058–F-065 resolved for scheduled W8 scope; F-034/F-044/F-045 compatibility review remains W9.1. Existing staging ownership and cleanup limitations remain. No new benchmark measurements; final performance gate and formal M5 tag remain W9. Preserve local validation evidence before cleanup.

## W9.1–W9.10 — Final cleanup candidate

W8 accepted by user; starting baseline 1,954 tests per configuration. This candidate removes the library-level native OBJ compatibility adapter (native diagnostic policy now private to inspector and exercised by the original tests), removes the index-copy texture exporter overload and metadata predicate aliases, and migrates source adapter types to the canonical `wow::sources::wowexport` namespace with no legacy aliases. The source-specific cache lives under sources and retains only common `WowExportLoadedAsset` results; the decoded texture cache lives under loaders; generic ResourceCache remains in resource_management. Existing caller-owned index, provider, cache lifetime, error and provenance policies remain. Common-only callers do not retain native diagnostics. Retained render-batch binding diagnostics now contain native lookup index, texture index and resolution status, while full bindings remain transient during conservative material sharing. Common texture state is owned by ModelAsset. Native material tables, shader traits, native units and explicit diagnostic loader results remain supported advanced contracts. Retained dependency summaries remain derived from traits/material state; transient dependency calculations remain necessary.

Directory/namespace audit: source paths and definitions agree, except intentional cross-namespace forward declarations. No internal wow include missing or incorrectly cased. Direct module include graph has no cycles. The diagnostic source result exposes assembly's ResolvedM2Model as an explicit narrow advanced-contract dependency; source acquisition does not call assembly directly. Primary interfaces are common assets, loading context, source loadAsset/cache and common exporter; native parsers, assembly drafts and diagnostic results are advanced interfaces; inspector presentation/policy is application-private. Public install/export packaging remains out of scope.

Tests: shared BinaryFixture primitives reused by M2 and BLP fixtures; all local TemporaryDirectory classes consolidated on one RAII fixture, which now fails explicitly if no directory can be allocated. Literal TEST/TEST_F/TEST_P declaration audit against the W8 archive found no removals and one addition for retained binding provenance. This is a declaration inventory, not exhaustive behavioral or parameterized-test coverage. Expected 1,955 tests per configuration if the W8 count and integration configuration are unchanged. Removed empty unregistered RegressionSnapshot.cpp; all 145 C++ translation units in src/tools/tests have explicit CMake registrations (including optional integration targets). Opt-in WOW_ENABLE_WARNINGS enables /W4 on MSVC and -Wall -Wextra -Wpedantic on GNU/Clang; WOW_ENABLE_SANITIZERS enables ASan+UBSan on non-MSVC GNU/Clang, rejects unsupported frontend explicitly. The one observed GCC signedness warning in BLP mip count is corrected. No default compiler flag change or new performance claim.

Verification status: static source/registration/case/dependency/test-declaration audits passed. GCC C++20 syntax checks passed for production library/inspector translation units excluding JSON-dependent WowExportManifestLoader.cpp; the available environment lacks nlohmann/json and GoogleTest, so full CMake configure/build, Windows MSVC, real-asset/CLI behavior, warning-enabled full build, sanitizer suite, memory profiling and five-run benchmarks remain local verification obligations. The roadmap items remain candidate pending that evidence; W9.11/W9.12 and M5 closure are not accepted. No snapshot regeneration or test removal intended.

## M5 final acceptance — 2026-12-11

Validated production revision: `b012eda3b7a3d08af71f3dffe6ecd3774e33c7f8` on `feature/refactor`. The final supplied validation log and archive manifest identify the same clean revision. All 406 manifest file SHA-256 hashes match. The log records 47 passed checks, one expected Waterfall textured-export failure, zero unexpected failures, zero intentional skips and zero missing prerequisites (84.518 seconds). Debug and Release each pass 1,952 unit and 3 integration tests (1,955 total). User confirms four visual asset checks in Blender and no observed compiler warnings. The two committed regression JSON snapshots are byte-identical to the W8 archive, and integration tests and reference package hash checks passed. No snapshot regeneration is required.

Independent final static checks: 145 C++ translation units under src/tools/tests have their filenames present in CMake registration text; zero missing or mis-cased literal wow includes; direct module include graph acyclic; old M2ObjExportCompatibility file absent. This is a static inventory, not an exhaustive semantic or cross-platform audit. The Windows build and runtime results are from the supplied log, not independently rerun here. No sanitizer execution or memory profile is evidenced. Warning-free observation is user-reported, not proof of a warning-free clean build on all toolchains.

### Performance acceptance recommendation

Five independent Release runs, warm cache, three warmups and twenty measured iterations per operation per run. All five completed. Values below are milliseconds; baseline is the documented W3 five-run mean of medians; final is W9 mean of medians; SD is final sample standard deviation. Positive change means slower. No runs excluded.

| Asset | Operation | W3 | W9 | W9 SD | Change |
|---|---|---:|---:|---:|---:|
| DesolaceRock01 | M2_SKIN_read | 0.17677 | 0.17979 | 0.01729 | +1.71% |
| DesolaceRock01 | M2_SKIN_parse_and_assemble_memory | 0.04498 | 0.04921 | 0.01407 | +9.40% |
| DesolaceRock01 | manifest_aware_load | 0.40719 | 0.53218 | 0.01796 | +30.70% |
| DesolaceRock01 | BLP_read_parse_decode_all_mips | 4.71092 | 4.75943 | 0.10858 | +1.03% |
| DesolaceRock01 | OBJ_MTL_TGA_export | 13.24417 | 13.44241 | 0.33074 | +1.50% |
| DesolaceRock01 | load_and_export | 13.82907 | 14.14864 | 0.09244 | +2.31% |
| SwampSorrowCanopyTree02 | M2_SKIN_read | 0.17151 | 0.16960 | 0.00207 | -1.11% |
| SwampSorrowCanopyTree02 | M2_SKIN_parse_and_assemble_memory | 0.03522 | 0.03819 | 0.00606 | +8.43% |
| SwampSorrowCanopyTree02 | manifest_aware_load | 0.42702 | 0.55408 | 0.03921 | +29.76% |
| SwampSorrowCanopyTree02 | BLP_read_parse_decode_all_mips | 26.15364 | 25.69434 | 0.23600 | -1.76% |
| SwampSorrowCanopyTree02 | OBJ_MTL_TGA_export | 37.40197 | 36.82201 | 0.26281 | -1.55% |
| SwampSorrowCanopyTree02 | load_and_export | 37.68403 | 38.60855 | 0.73566 | +2.45% |

Compared with the W0 single-run medians (indicative only, not equivalent protocols), end-to-end export changes from 14.06805 to 14.14864 ms for rock (+0.57%) and 38.29860 to 38.60855 ms for tree (+0.81%). Compared with W3, end-to-end export increases 2.31% and 2.45%. Manifest-aware loading increases 30.70% and 29.76% (about 0.125 and 0.127 ms per model). This is a real observed stage-level slowdown, not explained by this audit; do not infer causation or extrapolate to large scenes without measurement. In-memory assembly also increases modestly in absolute terms. Recommend accepting current small-asset end-to-end performance for M5 while explicitly retaining manifest load profiling as a follow-up before large-scale imports. No formal threshold was previously established. Final user approval of this tradeoff is required before tagging. Memory profiling and sanitizer execution remain deferred verification, not passed checks. No new implementation is required by this recommendation.

### Final scope and remaining obligations

W9.1–W9.10 implementation accepted for scheduled scope, with W9.9/10 verification limited as noted above. W9.11 documentation prepared; W9.12 functional and timing evidence verified, performance disposition recommended subject to owner acceptance. Formal M5 tag not yet created. Preserve validation evidence before tagging. Future work includes full shader expressions, source coordinate convention verification, consumer packaging/install, cache eviction/concurrency, memory profiling, sanitizer execution and larger-scale load performance. No claim of universal parsing coverage or exhaustive Result-access safety. Historical checkpoint status statements remain historical, not the current status.
