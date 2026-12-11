# WoWAssetLibrary — Architectural findings register

Consolidated from prior source review discussions; not a fresh audit of the current working tree. Priorities: P1 architectural/correctness impediments, P2 maintainability or scalability, P3 smaller improvements. No P0 identified. Open findings include risks and proposals, not only confirmed defects. Reinspect source before implementation. Status: 11 resolved, 1 deferred, 60 open or partially addressed (including F-016 outside the validated scope).

| Finding | Priority | Summary | Work package | Status |
|---|---|---|---|---|
| F-001 | P1 | MTL tests omitted from CMake | W0.1/W9.8 | Resolved |
| F-002 | P1 | Filename case mismatch | W9.10 (early) | Open |
| F-003 | P1 | OBJ exporter depends on M2 | W8.1–5 | Open |
| F-004 | P1 | Texture decoding inside exporter | W7.3/W8.4 | Open |
| F-005 | P1 | Per-model resource index ownership | W6.6–9/W7.4–8 | Open |
| F-006 | P2 | Repeated M2 parsing | W2.11–12/W7.1 | Open |
| F-007 | P2 | File cohesion and API visibility | W9.2–4 (throughout) | Open |
| F-008 | P2 | Result access audit | W1.2 | Resolved (current production scope; E1) |
| F-009 | P2 | Consumer build/package integration | Future | Deferred |
| F-010 | P3 | Consolidate ErrorCode and Error | W1.1 | Resolved |
| F-011 | P2 | Diagnostic context | W1.3 | Resolved |
| F-012 | P2 | Invalid Result access policy | W1.2 | Resolved |
| F-013 | P3 | Intermediate Result moves | W1.2 | Resolved |
| F-014 | P2 | BinaryFile ownership/copies | W1.4 | Resolved |
| F-015 | P2 | Borrowed-data lifetime contracts | W1.4/W3.10 | W1.4 validated; W3.10 open |
| F-016 | P2 | Diagnostic offset coordinates | W1.5 | W1.5 validated; broader audit not established |
| F-017 | P3 | Vector header consolidation | W1.6 | Resolved (existing shared types retained) |
| F-018 | P3 | Consistent FourCC usage | W0.1 | Resolved |
| F-019 | P2 | Shared array descriptor | W1.7/W2.4–10 | W1.7 validated; W2 follow-on open |
| F-020 | P2 | Repeated array parsing | W1.7/W2.4–10 | W1.7 validated; W2 follow-on open |
| F-021 | P3 | Binary math helpers | W1.8 | Resolved |
| F-022 | P2 | Repeated header array validation | W1.7/W2.7–10 | W1.7 validated; W2 follow-on open |
| F-023 | P2 | Partial native validation guarantees | W2.7–12 | Open |
| F-024 | P2 | Native parser file cohesion | W2.4–10 | Materials/textures addressed; remaining open |
| F-025 | P2 | Shared BC size calculations | W2.1–2 | Resolved by W2.2 |
| F-026 | P2 | Native buffer ownership/copies | W2.3/W2.8/W5.8 | BLP addressed by W2.3; remaining work open |
| F-027 | P2 | Vertex attribute validation | W3.2 | Open |
| F-028 | P2 | Mesh section ownership | W3.3/W5.1 | Open |
| F-029 | P3 | Reusable math operations | W1.6/W3.2 | W1.6 validated; W3.2 open |
| F-030 | P1 | Complete common shader/material representation | W3.6–7/W4.6–10 | Open |
| F-031 | P2 | Material ownership/deduplication | W3.7–9/W5.5 | Open |
| F-032 | P2 | Canonical resource identity | W3.5/W6.2 | Open |
| F-033 | P2 | Separate preview policy | W3.8/W4.9 | Open |
| F-034 | P2 | Retained duplicate binding data | W5.6–8/W9.1 | Open |
| F-035 | P2 | Common asset ownership contracts | W3.10 | Open |
| F-036 | P2 | Canonical coordinates | W3.4 | Open |
| F-037 | P3 | Common asset header consolidation | W3.1 | Open |
| F-038 | P1 | Rendering semantics in assembly | W4.1–6 | Open |
| F-039 | P2 | Shader definition/trait consolidation | W4.2–3 | Open |
| F-040 | P3 | Known shader range checks | W4.4 | Open |
| F-041 | P2 | Shader names and metadata tables | W4.2–4 | Open |
| F-042 | P2 | Native material/texture flags | W4.5 | Open |
| F-043 | P1 | Separate material construction from geometry | W4.7–8/W5.4 | Open |
| F-044 | P2 | Redundant dependency information | W4.7–10 | Open |
| F-045 | P1 | Authoritative model vs diagnostics | W5.6–8/W7.9/W9.1 | Open |
| F-046 | P3 | Intermediate index allocation | W5.1–2 | Open |
| F-047 | P2 | Resolution completeness | W4.10 | Open |
| F-048 | P2 | Fragmented native assembly input | W2.11/W5.3 | Open |
| F-049 | P3 | Filesystem normalization | W1.9 | Resolved |
| F-050 | P2 | Identity scope and physical paths | W6.2 | Open |
| F-051 | P1 | Quadratic index registration copying | W6.3 | Open |
| F-052 | P2 | Cohesive native parsing orchestration | W2.11–12/W7.1 | Open |
| F-053 | P2 | Native dependency discovery vs manifest validation | W7.2/W7.7 | Open |
| F-054 | P3 | Category-aware lookup efficiency | W7.7 | Open |
| F-055 | P2 | Index primary model resources | W6.4 | Open |
| F-056 | P1 | Reusable texture loading and caching | W3.11/W6.9/W7.3 | Open |
| F-057 | P2 | Isolate wow.export adapter | W7.5–6 | Open |
| F-058 | P2 | Token/path validation overlap | W8.6 | Open |
| F-059 | P2 | Repeated serialization | W8.7 | Open |
| F-060 | P2 | Incomplete export packages on failure | W8.8 | Open |
| F-061 | P2 | Texture identity and deduplication | W6.10/W8.3 | Open |
| F-062 | P2 | Repeated CLI parsing orchestration | W2.12/W8.10 | Open |
| F-063 | P2 | BLP inventory classification duplication | W2.3/W8.10 | Support classification shared; presentation follow-on W8.10 |
| F-064 | P3 | CLI diagnostic formatting | W8.12 | Open |
| F-065 | P3 | CLI dispatch/argument validation | W8.11 | Open |
| F-066 | P2 | Binary fixtures | W9.5 (incremental) | Open |
| F-067 | P2 | Filesystem fixtures | W9.6 (incremental) | Open |
| F-068 | P2 | Preserve behavioral coverage | W9.7 (throughout) | Open |
| F-069 | P1 | Real-asset integration tests | W0.2–3/W9.12 | Resolved |
| F-070 | P2 | Performance and memory baseline | W0.4/W9.12 | Open — timing baseline captured |
| F-071 | P2 | CMake source completeness | W9.8 (early) | Open |
| F-072 | P2 | Warnings and sanitizers | W9.9 (early) | Open |

## Closure policy

Record source locations, actual change, regression evidence and commit when closing each finding. A planned work package is not evidence of resolution. Reassess priorities when implementation reveals new evidence. F-001 and F-018 were reconfirmed locally at the W0.1 baseline (1,649 passing tests in each of Debug and Release). See verification evidence below. F-009 packaging/install/Unreal build integration remains deferred, while portability and CMake hygiene are covered by F-002, F-071 and F-072.

## W0.1 verification evidence

Baseline commit: `661e6c6038ea26c92a0cf36d54fbe15d851137cd`.

- F-001: `tests/CMakeLists.txt` explicitly registers `exporters/MtlWriterTests.cpp` in `wow_asset_tests`. User confirmed inclusion in the validated builds. Original fix commit not independently identified.
- F-018: baseline commit message is `added 4cc logic to blp files`; user confirmed inclusion in the validated builds. Exact source locations and diff have not been independently inspected.
- Both findings retain their existing Resolved status. Clean Debug and Release suites each passed 1,649 tests, as reported by the user.

## W0 completion evidence

- F-069: `tests/regression/` provides checksums, snapshot serialization, capture and comparison; `tests/integration/ModelRegressionTests.cpp` and its CMake registration provide two opt-in real-asset tests. Both passed in Debug and Release; independent captures matched and JSON SHA-256 hashes matched. Reference snapshots committed by user; exact commit hash not supplied. W9.12 remains a final revalidation gate.
- F-070: `tests/regression/BenchmarkMain.cpp` and its CMake target provide a standalone warm-cache Release benchmark. Twelve operation/asset summaries captured; see `RegressionBaseline.md`. Memory/allocations not measured; keep open for W9.12. Benchmark commit hash not supplied.
- F-068 remains open: two real assets supplement existing unit coverage but do not complete the coverage audit. No other finding is closed by the existence of regression safeguards.

## W1.1 completion evidence

- F-010: Consolidated `ErrorCode` and `Error` in `include/wow/core/Error.h`; removed `ErrorCode.h` after 50 include replacements and nine redundant include removals. Existing error contracts and Result implementation preserved.
- Added six runtime tests and two compile-time assertions in `tests/core/ErrorTests.cpp`. User reported successful Debug compilation and all 1,713 tests passing.
- W1.1 committed at `b8e0ad9`; subsequent W1.2 validation confirmed both real-asset tests and unchanged snapshots. No snapshot regeneration authorized.

## W1.2 implementation evidence

- F-012: All seven accessors terminate on invalid access in Debug and Release; seven exit tests verify the termination handler is invoked.
- F-013: Private constructors accept rvalue references; public factories unchanged. Three move-count tests verify successful construction. 29 error propagation moves and section value transfer implemented.
- Seven compile-time accessor checks and two error ownership tests added; 12 new runtime tests. User confirmed 1,725 tests in each configuration, both real-asset regressions, unchanged snapshots and clean whitespace checks.
- F-008 remains open: refreshed include/src inventory contains 321 matching access lines (including non-Result accesses); representative state, bounds, lifetime and move checks found no confirmed violation, but exhaustive control-flow verification is not established. Tools were not included in the refreshed archive.

## W1.3 completion evidence (2026-12-08)

- F-011: Shared inline `wow::core::withContext(Error, std::string_view)` in `include/wow/core/Error.h` centralizes message prefixing while preserving code and optional offset. Seven new tests in `tests/core/ErrorTests.cpp` cover formatting, metadata, copying, moving and nested context. Specialized wrappers may delegate to the shared helper.
- Consumer migration reported complete. An ADL ambiguity required migrating local helpers in the same buildable batch. A wrong Result error access and a missing diagnostic prefix were detected by existing tests and corrected without weakening tests. Updated `WowExportModelLoader.cpp` reviewed directly; other final migrated files not independently inspected.
- User confirmed full Debug and Release suites pass (expected 1,732 tests each), unchanged regression snapshots and clean Git checks. W1.3 commit pending; W1.2 committed, hash not supplied. F-008 remains open.

## W1.4 — Binary ownership and borrowing (2026-12-08)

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
