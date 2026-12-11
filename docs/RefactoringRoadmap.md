# WoWAssetLibrary — Refactoring roadmap

Status: W0 complete; M0 and M1 established. W1 complete at `da8ae09` (user-reported committed and pushed). W2.2 validated and committed; W2.3 acceptance record prepared. Historical package evidence below records status at each checkpoint.

## Baseline and milestones

Verified W0.1 build baseline: 1,649 passing tests in each of Debug and Release at commit `661e6c6038ea26c92a0cf36d54fbe15d851137cd`. M0 was established on documentation commit `f9163aa412b11a3f1d1b8ab4acc919110c60bf7f` (user-reported). F-001 and F-018 locally reconfirmed. W0 final validation: 1,707 passing tests in each configuration, two real-asset snapshots independently reproduced with identical JSON hashes, Blender validation, and Release timing baseline captured. See `RegressionBaseline.md` for commands, evidence and limitations. M1 established at `d3b67ee` with tag `refactor-regression-ready` (user-reported). Production migration began with W1.1.

| Milestone | Gate | Suggested tag |
|---|---|---|
| M0 | Clean validated original source, before W0 (established) | pre-architecture-refactor |
| M1 | W0 complete (established at d3b67ee) | refactor-regression-ready |
| M2 | W2 complete | refactor-native-formats |
| M3 | W5 complete | refactor-common-assets |
| M4 | W7 complete | refactor-resource-loading |
| M5 | W9 complete | architecture-refactor-complete |

At every commit: compile, affected tests, full Debug suite, relevant integration tests, update CMake and findings. At each workstream: full Release build/tests. At major milestones: both reference models, Blender material preview, relevant performance comparisons. Sanitizers where supported, particularly before/through ownership and parsing changes. Warnings target-specific; no blanket Werror initially. Tests preserve behavior rather than exact test counts. Performance benchmarks separate from correctness tests; record configuration, workload and measurements, not flaky timing thresholds. Optional real-asset tests fail clearly if explicitly enabled but resources missing. Use exact comparisons where possible and justified tolerances/semantic export comparisons where intentional differences occur.

## Execution order and packages

W0 → W1 → W2 → W3 → W4 → W5 → W6 → W7 → W8 → W9. Compatibility edits across modules are allowed to maintain working builds. Resource identity precedes shared resource management; atomic registration precedes shared index; common shader/material semantics precede exporter migration; remove compatibility only after all consumers migrate. Introduce casing fixes, fixture reuse, CMake completeness checks and warning/sanitizer configurations early, with final audit in W9.

### W0 — Regression safeguards

- [x] W0.1 — Confirm Git/build baseline
- [x] W0.2 — Capture reference outputs
- [x] W0.3 — Add optional real-asset integration tests
- [x] W0.4 — Capture performance baseline (execution time; memory profiling remains open under F-070/W9.12)

Exit gate: Both models reproducibly validated; Debug and Release suites passed. Seven implementation batches complete: checksum, serialization, capture, comparison/CLI, integration, reference validation, benchmark. M1 established at `d3b67ee`; clean synchronized branch reported before W1. No routine manual snapshot regeneration; run integration tests as part of full Debug validation with the opt-in configuration enabled.

### W1 — Core, math and I/O

- [x] W1.1 — Consolidate Error/ErrorCode (committed at `b8e0ad9`)
- [x] W1.2 — Strengthen Result contracts (F-008 closed in E1)
- [x] W1.3 — Centralize diagnostic context (validated; commit pending)
- [x] W1.4 — Binary ownership/borrowing (committed at `dc26cad`)
- [x] W1.5 — Absolute diagnostic offsets (committed; hash not supplied)
- [x] W1.6 — Consolidate math types (validated)
- [x] W1.7 — Shared array infrastructure (validated; commit not independently confirmed)
- [x] W1.8 — Binary math helpers (validated; commit not independently confirmed)
- [x] W1.9 — Filesystem normalization (validated; commit pending)

W1.1 evidence: 59 consumers migrated, obsolete header removed, six runtime tests and two compile-time assertions added. All 1,713 Debug tests passed (user-reported). Committed at `b8e0ad9`; subsequent W1.2 validation confirmed real-asset regressions and unchanged snapshots.

W1.2 evidence: seven checked accessors, optimized private constructors, unsupported Error specialization restriction, 12 new runtime tests and seven compile-time checks, 29 error propagation moves. Debug and Release each passed 1,725 tests; both real-asset regressions passed and snapshots unchanged (user-reported). F-012 and F-013 resolved; F-008 remains open and must be completed before the W1 exit gate. Implementation committed (hash not supplied).

W1.3 evidence (2026-12-08): shared Error context helper, seven new unit tests, consumer migration reported complete. ADL conflict, incorrect Result access and missing diagnostic prefix corrected; existing tests retained. User confirmed both full suites passing (expected 1,732 tests each), unchanged snapshots and clean Git checks. F-011 resolved; commit pending. Next: W1.4 (now validated).


W1.4 validated 2026-12-08 and committed at `dc26cad`. BinaryFile and M2Container are move-only; borrowing accessors reject temporary owners. BinaryFile::releaseData() && transfers allocation, empties the buffer and preserves the path. BinaryReader and ChunkReader remain copyable with independent cursors; direct temporary owning ranges are rejected, but explicit dangling spans remain caller responsibility. ChunkView and subreaders borrow storage, not the originating reader. M2Container moves reset storage and metadata to a safe empty state, not a parsed model. parse(span) retains independent ownership; parseOwned(vector by value) transfers allocation when passed an rvalue. Both share metadata validation before attaching storage. M2ModelLoader accepts an existing container; private loadParsed and friendship with WowExportModelLoader permit reuse of the validated header. Manifest-aware loading eliminates two full M2 buffer copies and one container and header parsing pass; filesystem loading eliminates one copy. Offset semantics were unchanged in W1.4; see W1.5 for subsequent changes.

Validation: user reported full Debug and Release suites passing, both reference regressions passing, unchanged committed snapshots and clean whitespace checks. Expected 1,745 runtime tests per configuration (1,732 + 15 new - 2 obsolete copy tests); 82 new compile-time assertions. Two obsolete M2Container copy tests were removed after a compiler error exposed the intentional contract change. Ownership, zero-copy allocation transfer, moved-from safety, diagnostic equivalence and selected loader output equivalence are covered. No new CMake test files. F-014 resolved; F-015 W1.4 scope validated, broader W3.10 lifetime audit remains open; F-008 remains open. No new milestone tag. Subsequently validated in W1.5.

## W1.5 — Absolute diagnostic offsets (2026-12-08)

Committed (hash not supplied). `include/wow/core/Error.h` provides `absoluteOffset(optional<size_t>, size_t)` and `rebaseError(Error, size_t)`. Unknown origins and unrepresentable sums produce absent offsets, not wrapped arithmetic. Rebasing preserves code and message; context formatting remains independent.

`BinaryReader` and `ChunkReader` accept an optional base offset (default zero). `baseOffset()` and `absolutePosition()` return optional absolute coordinates. Cursor positions, bounds, seek/readAt/subreader arguments and chunk header/payload fields remain relative to the supplied span. Subreaders and chunk payload readers propagate the origin; `ChunkView` exposes absolute header and payload offsets. Valid reads remain possible when the absolute origin is unknown. Temporary owning ranges remain rejected with or without an explicit base.

Six array parsing paths (M2 vertex, material and lookup; SKIN topology, submesh and texture unit) use offset-aware readers instead of manual error adjustment. Native M2 parser diagnostics remain model-relative; `M2ModelLoader` and `WowExportModelLoader` use the existing `M2Container::modelOffset()` to translate native M2 parsing errors once at the loader boundary. SKIN errors remain relative to their own file; container errors are not rebased again. Binary descriptor interpretation is unchanged. This is an intentional diagnostic behavior change, not a change to successful parsing or ownership.

Validation: 17 new runtime tests across six existing test files and six compile-time assertions; expected total 1,762 per configuration (1,745 + 17). The user confirmed Debug and Release suites pass and Git snapshot/whitespace checks pass. Four new BinaryReader tests required TEST_F rather than TEST to match the existing fixture; no production correction was required. No baseline regeneration or new performance benchmark. Evidence is user-reported; local full builds were not executed here. F-016 is addressed for the W1.5 reader/chunk and M2/SKIN parsing and loader scope; other codec and semantic diagnostics have not been exhaustively audited. F-008 and the broader F-015 lifetime audit remain open. Subsequently validated in W1.6.

## W1.6 — Consolidate math types (2026-12-08)

Validated; commit not independently confirmed. Existing `wow::math::Vector2`, `Vector3` and `BoundingBox` are already shared canonical types. Retain separate headers, float components, zero defaults, aggregate initialization and exact component-wise equality. No type migration or new math abstractions are required. F-017 is resolved by retaining the existing consolidated types rather than merging headers.

Header-only `math::isFinite` overloads centralize component checks using `std::isfinite`; `math::expand(BoundingBox&, const Vector3&)` performs constexpr component-wise min/max. Expansion assumes initialized bounds and finite inputs. StaticMesh retains mesh traversal, first-point initialization, empty-mesh behavior and validation policy; ObjWriter retains exporter-specific coordinate and UV transformations. F-029 is addressed for W1.6; remaining W3.2 opportunities stay open. Binary math reading was deferred to W1.8 (F-021; now validated).

Validation: five production files changed; three new math test files registered in tests/CMakeLists.txt. Fourteen runtime tests and twenty compile-time assertions added; expected total 1,776 tests per configuration (1,762 + 14). User confirmed Debug and Release, regression snapshot and Git checks pass. No new benchmark or baseline regeneration. Subsequently validated in W1.7.

Exit gate: Foundations tested, existing consumers functional; E1–E3 accepted, E4 commit/push pending.

## W1.7 — Shared array infrastructure (2026-12-08)

Validated; commit not independently confirmed. F-019, F-020 and F-022 are addressed for the W1.7 scope; their W2 follow-on work remains open. `wow::io::ArrayDescriptor` replaces `wow::formats::m2::M2Array` without a compatibility alias. The eight-byte count/offset representation, zero-size rejection, overflow checks, empty-array semantics and borrowed range resolution are preserved. Four descriptor diagnostics deliberately drop the M2 prefix; format-specific context, error codes and offsets remain preserved.

`io/ArrayParser.h` provides header-only `parseArray<T>`: resolve the range, check vector capacity, reserve storage, construct a bounded offset-aware reader, invoke the record callback and move successful records into the owning vector. Resolution context is optional; element errors propagate unchanged. The callback must consume exactly one record on success; this contract is documented but not enforced at runtime. Texture callbacks retain access to the full model span for filename references. `io/ArrayValidation.h` provides shared header-overlap and range validation, preserving overlap precedence and caller-provided diagnostics. Native parsers retain record layouts, validation order and loader-level rebasing.

Migrated M2/SKIN headers and parsers, existing tests, CMake registrations and both asset inspector consumers. Removed the obsolete M2Array header, implementation and test file; descriptor tests relocated to `tests/io/ArrayDescriptorTests.cpp`. Repository-wide search confirmed no remaining M2Array references. Initial delivery exposed future-dated ZIP timestamps causing Ninja regeneration loops and missed inspector consumers; timestamps were corrected and inspector type references migrated. Future packages should normalize archive timestamps and audit all repository consumers, including tools.

Validation: 13 ArrayParserTests and 9 ArrayValidationTests added, covering traversal, move-only elements, empty and invalid arrays, overflow, context, error propagation, bounded readers, offsets and header validation precedence. User confirmed all 1,798 tests pass in Debug and Release (1,776 + 22), both real-asset regressions pass, committed snapshots remain unchanged and Git whitespace checks pass. No baseline regeneration or new performance benchmark. Vector-capacity rejection is not directly exercised; callback record-size enforcement remains outside this scope. Evidence is user-reported; full MSVC builds were not executed here. Subsequently validated in W1.8.

## W1.8 — Shared binary math reading helpers (2026-12-08)

Validated; commit not independently confirmed. F-021 is resolved for the identified native parser consumers. `wow::io::BinaryMathReader` (header and implementation) provides free functions `readVector2`, `readVector3` and `readBoundingBox`, returning `core::Result` of the canonical math types. Math types remain independent of I/O. A compile-time assertion requires four-byte floats; byte order is delegated to BinaryReader. Components are read in X/Y/Z order, with bounding boxes read minimum then maximum using two vector reads.

Each helper preflights the complete byte range (8, 12 or 24 bytes). Insufficient input returns OutOfBounds with the absolute starting position (or absent offset when unknown) and leaves the cursor unchanged. Diagnostics are `Incomplete Vector2.`, `Incomplete Vector3.` and `Incomplete BoundingBox.` respectively. Successful reads advance by the full size. No coordinate conversion, finite-value checks or bounds normalization occurs at this layer.

Five local helpers and seven call sites were migrated across M2HeaderParser, M2VertexParser and SkinSubmeshParser. Existing full-header/record checks and guarded Result access preserve parser diagnostics and native layouts. No changes to BinaryReader or math types. Six production files added or modified, including the source CMake registration. The condensed source excludes tools; independent repository-wide helper inventory is not established.

Validation: 13 new BinaryMathReaderTests registered in tests/CMakeLists.txt cover component ordering, successful cursor advancement, truncation and unchanged cursor, absolute and unknown offsets, sequential reads, non-finite values and inverted bounds. User confirmed all 1,811 tests pass in Debug and Release (1,798 + 13), both real-asset regressions pass, committed snapshots remain unchanged and Git whitespace checks pass. This is 162 tests above M0 and 104 above M1. Production syntax checks used GCC; full MSVC and runtime validation is user-reported. No new performance benchmark or baseline regeneration. Subsequently validated in W1.9.

## W1.9 — Filesystem normalization (2026-12-10)

Validated; commit pending. F-049 resolved for existing production normalization sites. `include/wow/io/PathUtils.h` and `src/io/PathUtils.cpp` provide three free functions in `wow::io`: `normalizeLexicalPath(path)` applies lexical normalization and preferred separators; `normalizeAbsolutePath(path, error_code&)` delegates absolute conversion to the standard library, returns its result on error, and otherwise applies lexical normalization; `removeTrailingSeparator(path)` removes a trailing separator using parent_path when no filename exists and the path is not its root. Trailing separator removal remains opt-in. These are physical filesystem utilities, not logical WoW resource identity operations. No canonicalization, symlink resolution, case conversion or existence requirement is introduced. Lexical containment is not a symlink security guarantee.

Six normalization sites migrated across AssetResourceIndex, WoWExportManifestLoader, ObjModelExporter and ObjTextureExporter; existing consumer diagnostics and validation remain intact. Only the manifest loader explicitly removes trailing separators. Seven production files added or modified including source CMake registration. User's repository-wide search including untracked files found the underlying normalization operations only in PathUtils.cpp and existing tests. Existing tests retain independent expected-path construction rather than reuse production utilities.

Validation: 15 new PathUtilsTests registered in tests/CMakeLists.txt cover relative and absolute normalization, parent components, preferred separators, empty lexical paths, nonexistent paths, successful error-code clearing, root preservation, trailing separators and idempotence. User confirmed all validation checks, including 1,826 tests in each of Debug and Release (1,811 + 15), both real-asset regressions, unchanged committed snapshots and Git whitespace checks. This is 177 tests above M0 and 119 above M1. Forced absolute-conversion failure is not directly tested because portable failure induction was not established. GCC syntax checks covered PathUtils and three consumers; manifest loader could not be independently compiled due to missing nlohmann/json.hpp. Full MSVC and runtime validation is user-reported. No new benchmark or snapshot regeneration.

All nine W1 implementation packages and technical exit gates are accepted. E4 documentation is prepared; local checkpoint commit and push remain pending. No new milestone tag; M2 remains gated on W2 completion.


## W1 exit gate — 2026-12-10

E1: F-008 closed for the current production library and inspector scope, not as a proof of every possible runtime path. The initial inventory contained 400 textual value/error candidates across 41 files, including non-Result accesses. The E1 patch changes 19 source files, removes 67 lvalue error extraction sites and adds three owned-buffer parsing calls. Final archive-overlay inspection confirmed these counts, no obsolete M2Array or ErrorCode.h references, no direct SKIN-to-M2 header includes, centralized filesystem normalization, and no arrow-based consumer accesses (only internal Result delegation). No public API or test count changes in E1. User confirmed both full builds, real-asset regressions, unchanged snapshots and Git checks; all six CLI smoke tests returned zero with corrected inputs. Expected 1,826 tests per configuration, +119 versus M1 and +177 versus M0. CLI logs confirm 191/195 vertices, 316/175 triangles, 1/4 sections and exact native bounding boxes for rock/tree. This is not a fresh local MSVC build or a formal control-flow proof.

E2: Final single-run Release benchmark accepted by user; manifest-aware load within 0.5% of W0, end-to-end +3.37%/+4.65%, in-memory parse +6.35/+5.05 microseconds. Causality and repeatability are unestablished. No optimization changes required. Historical results retained; future checkpoints use five independent runs, three warmups and twenty measured iterations each, mean of run medians and sample standard deviation, retaining individual results. See RegressionBaseline.md.

E3: W1 foundation objectives met. F-015 broader lifetime audit (W3.10), F-016 diagnostics outside W1 scope, F-019/F-020 native format follow-on (W2.4–10), F-022 header validation follow-on (W2.7–10), and F-029 common math follow-on (W3.2) remain open. Other findings retain their existing dispositions. W2 starts with BC relocation, compressed size and BLP classification/ownership, then M2 and SKIN native organization. No new format features or engine integration in this checkpoint.

E4: W1 committed and pushed on feature/refactor at da8ae09 (user reported). M2 tag remains reserved for W2 completion.

### W2 — Native formats

- [x] W2.1 — Relocate BC (validated and committed)
- [x] W2.2 — Shared compressed size (validated and committed)
- [x] W2.3 — BLP classification/ownership (conditional on local acceptance)
- [x] W2.4 — M2 materials
- [x] W2.5 — M2 textures
- [ ] W2.6 — M2 vertices
- [ ] W2.7 — M2 lookup/header
- [ ] W2.8 — M2 container
- [ ] W2.9 — Move SKIN beneath M2
- [ ] W2.10 — SKIN parser migration
- [ ] W2.11 — Cohesive native representations
- [ ] W2.12 — Complete native parsing interfaces

Exit gate: Native records, geometry and decoded pixels preserved.

### W3 — Common assets

- [ ] W3.1 — Consolidate headers
- [ ] W3.2 — Vertex validation
- [ ] W3.3 — Mesh section ownership
- [ ] W3.4 — Document coordinates
- [ ] W3.5 — Resource identity
- [ ] W3.6 — Shared Shader contract
- [ ] W3.7 — Material representation
- [ ] W3.8 — Separate preview policy
- [ ] W3.9 — Material-indexed batches
- [ ] W3.10 — Ownership contracts
- [ ] W3.11 — TextureAsset

Exit gate: Common types express existing rendering without native records.

### W4 — Rendering

- [ ] W4.1 — Establish module
- [ ] W4.2 — Pixel shader consolidation
- [ ] W4.3 — Vertex shader consolidation
- [ ] W4.4 — Shader selection/names
- [ ] W4.5 — Native flags
- [ ] W4.6 — Common shader interpretation
- [ ] W4.7 — Texture binding resolution
- [ ] W4.8 — Common material construction
- [ ] W4.9 — Shader analysis
- [ ] W4.10 — Equality and resolution status

Exit gate: All existing mappings and supported semantics preserved.

### W5 — Assembly

- [ ] W5.1 — Mesh/section assembly
- [ ] W5.2 — Eliminate intermediate indices
- [ ] W5.3 — Cohesive inputs
- [ ] W5.4 — Integrate materials
- [ ] W5.5 — Material deduplication
- [ ] W5.6 — Authoritative ModelAsset
- [ ] W5.7 — Optional diagnostics
- [ ] W5.8 — Reduce retained copies

Exit gate: Authoritative common reconstruction with temporary compatibility only.

### W6 — Resource management

- [ ] W6.1 — Rename module
- [ ] W6.2 — Identity/path policy
- [ ] W6.3 — Atomic batch registration
- [ ] W6.4 — Index primary models
- [ ] W6.5 — Binary resource ownership
- [ ] W6.6 — Provider interface
- [ ] W6.7 — Filesystem provider
- [ ] W6.8 — Shared index ownership
- [ ] W6.9 — Model/texture caching
- [ ] W6.10 — Central identity comparisons

Exit gate: Atomicity, dataset scope and reuse tested.

### W7 — Loaders and sources

- [ ] W7.1 — Simplify M2 loader
- [ ] W7.2 — Dependency discovery/selection
- [ ] W7.3 — TextureLoader
- [ ] W7.4 — AssetLoadingContext
- [ ] W7.5 — Relocate wow.export adapter
- [ ] W7.6 — Consolidate manifests
- [ ] W7.7 — Category-aware validation
- [ ] W7.8 — Shared resources
- [ ] W7.9 — Common loading results

Exit gate: One parse per uncached reconstruction; inputs can be destroyed.

### W8 — Exporters and inspector

- [ ] W8.1 — Independent writer contracts
- [ ] W8.2 — Move serialization to formats
- [ ] W8.3 — Common material mapping
- [ ] W8.4 — Delegate texture loading
- [ ] W8.5 — ModelAsset export
- [ ] W8.6 — Token/path validation
- [ ] W8.7 — Remove redundant serialization
- [ ] W8.8 — Package failure handling
- [ ] W8.9 — Options/reports consolidation
- [ ] W8.10 — Inspector parsing workflows
- [ ] W8.11 — CLI processing
- [ ] W8.12 — Diagnostic formatting

Exit gate: Both models export, unsupported materials rejected, CLI preserved.

### W9 — Final cleanup

- [ ] W9.1 — Remove compatibility
- [ ] W9.2 — Directory/namespace audit
- [ ] W9.3 — Dependency audit
- [ ] W9.4 — Public/private headers
- [ ] W9.5 — Binary fixtures
- [ ] W9.6 — Filesystem fixtures
- [ ] W9.7 — Coverage audit
- [ ] W9.8 — CMake completeness
- [ ] W9.9 — Warnings/sanitizers
- [ ] W9.10 — Casing/portability
- [ ] W9.11 — Documentation
- [ ] W9.12 — Final regression/performance

Exit gate: All gates passed; no obsolete compatibility or prohibited dependencies.

## Implementation protocol

From W2 onward, deliver each numbered package as one ZIP with analysis, implementation, consumer/CMake migration, tests and conditional replacement documentation. Discuss only significant architectural decisions or intentional behavior changes before implementation. Apply documentation after successful local validation, then commit and proceed. Do not proceed with a known regression. Use descriptive commits such as `refactor(core): consolidate error definitions`. Preserve explicit binary validation and native diagnostic information. Update this roadmap and findings register at each checkpoint.

## Scope exclusions

No new advanced shader calculations, collision parsing, WMO/ADT, animation, glTF export, Unreal integration or package/install infrastructure in this refactor. Cache eviction and concurrency deferred.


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
