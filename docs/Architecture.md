# WoWAssetLibrary — Target architecture

Status: W0 complete; M0 and M1 established. W1 complete at `da8ae09` (user-reported committed and pushed). W2.2 validated and committed; W2.3 acceptance record prepared. Historical package evidence below records status at each checkpoint.

## Purpose and scope

Parse native WoW assets and reconstruct engine-independent geometry, materials, textures and eventually collision, animation and world placements. wow.export is an extraction/source adapter, not the geometry or texture conversion engine. OBJ/MTL/TGA remain validation and interoperability consumers. Preserve the validated DesolaceRock01 and SwampSorrowCanopyTree02 outputs throughout refactoring.

## Modules and dependency rules

The following are permitted direct library dependencies, not required includes. No cycles or Unreal dependencies are permitted.

| Module | Responsibility | Permitted dependencies |
|---|---|---|
| core | Result, Error and diagnostic context | None |
| math | Mathematical value types | None |
| io | Binary reading, chunks, arrays, filesystem utilities | core, math |
| assets | Authoritative engine-independent data | core, math |
| formats | Native parsing, codecs and interchange serialization | core, math, io, assets |
| rendering | Native shader/material interpretation and common analysis | core, math, formats, assets |
| assembly | Geometry reconstruction and material association | core, math, formats, assets, rendering |
| resource_management | Resource identity lookup, access and caching | core, io, assets |
| loaders | Native dependency selection and reconstruction orchestration | core, io, formats, assets, assembly, resource_management |
| sources | External extraction adapters and manifest validation | core, io, assets, formats, resource_management, loaders |
| exporters | Common asset translation and package orchestration | core, math, io, assets, formats, rendering, resource_management, loaders |

Native records should not depend on reconstructed assets merely because their module permits that dependency. The top-level resources/ data directory is unchanged. Keep one production CMake target, wow::assets, until a concrete reason to split it exists. Separate primary public interfaces, advanced interfaces and private implementation headers.

## Target organization

Mirror applicable modules under include/wow/, src/ and tests/. Illustrative names, not mandatory one-type-per-file rules:

```text
core/                   Error.h, Result.h
math/                   Vector2.h, Vector3.h, BoundingBox.h
io/                     BinaryFile, BinaryReader, ChunkReader, FourCC,
                        ArrayDescriptor, ArrayParser, ArrayValidation, BinaryMathReader, FileSystem
formats/
  blp/                  BlpHeader, BlpTexture, BlpParser, BlpDecoder
  codecs/               BcDecoder
  m2/                   M2Container, M2Header, M2Model, M2Parser,
                        cohesive native record/parser families
    skin/               SkinProfile, SkinParser, native topology and records
  obj/                  ObjWriter, MtlWriter, MTL-specific records
  tga/                  TgaWriter
assets/                 ModelAsset, StaticMesh, Material, Shader, RenderBatch,
                        TextureReference, TextureBinding, TextureAsset, Image
rendering/
  m2/                   M2Shader, M2PixelShader, M2VertexShader,
                        M2MaterialInterpreter, M2TextureBindingResolver
assembly/m2/            Geometry and model assembly, optional diagnostics
resource_management/    AssetResourceIndex, ResourceProvider,
                        FilesystemResourceProvider, AssetCache
loaders/                M2ModelLoader, TextureLoader, AssetLoadingContext
sources/wowexport/      Manifest parsing, registration and source adapter
exporters/obj/          ObjMaterialMapper, ObjTextureExporter, ObjModelExporter
```

SKIN belongs under M2; WMO references M2 doodads indirectly rather than parsing SKIN. Organize future BONE/SKEL/ANIM under their owning format family only after verifying exclusivity. WMO and ADT modules are future extensions, not empty scaffolding to create now. Consolidate cohesive concepts, not arbitrary file counts.

## Common asset contract

- StaticMesh owns vertices, 32-bit indices, sections and bounds. Preserve overlapping sections, multiple batches per section, degenerate triangles and other deliberate supported cases. Validate finite attributes, ranges and triangle alignment. Keep current interleaved position/normal/two UV representation initially.
- ModelAsset owns geometry, material table and render batches. Batches reference section and material indices and preserve render order/layer information. Deduplicate only semantically equivalent materials.
- Material separates render state (blend, two-sided, unlit, depth test/write), shader semantics and texture bindings. Bindings carry resource reference, slot, sampler and coordinate selection. Preview policy is derived rather than authoritative binding data.
- Shared Shader contract exposes semantic behavior independent of M2/WMO/ADT IDs. Native-specific implementations or composition are acceptable; decide at W3.6 after examining actual shader tables. No consumer downcasts or RTTI requirement. Preserve native provenance optionally. Deterministic semantic equality is required; do not claim arbitrary mathematical equivalence. Distinguish recognized, semantically understood, unresolved and consumer-unsupported behavior. No silent fallback.
- TextureAsset is container-independent; Image is decoded RGBA8; BlpTexture is native. Models reference textures rather than own pixels. Avoid permanently retaining both compressed and decoded copies without need.
- Preserve existing validated M2 coordinate behavior. Document axes, handedness, units, winding and UV origin from actual source/reference assets; convert at consumer boundaries. Do not guess WMO/ADT transforms.

## Parsing, ownership and loading

Use shared bounded binary readers, explicit diagnostic origins, checked array descriptors and reusable record-reading helpers. Preserve format-specific validation and distinguish descriptor, bounds, record and semantic checks. Native parsers retain serialized flags and unknown values where appropriate. Cohesive parsed M2/SKIN representations should eliminate duplicate parsing while preserving partial inspection workflows. Establish explicit borrowing contracts and move-oriented large owners where appropriate; no blanket move-only rule. Reconstructed assets must outlive native input buffers.

Resource identity is distinct from physical path and consumer configuration. Scope identities to the relevant dataset; normalize absent IDs and define filename fallback without conflating structural equality with resolved identity. Maintain category-aware manifest validation and native SKIN selection order. Atomic batch registration must precede sharing a growing index. Providers locate/read resources; loaders reconstruct; caches retain reusable immutable assets keyed by identity and relevant configuration. Initial cache is synchronous with explicit clearing; eviction/concurrency deferred. Missing unused textures/LOD files remain permissible where existing behavior allows; required primary SKIN failures remain errors.

Assembly produces one authoritative ModelAsset plus optional native diagnostics referencing common entries where possible. Temporary compatibility interfaces may exist during migration but must be removed after the last consumer migrates. Source adapters must not be required by native loaders. Exporters consume common assets and reusable texture loading, enforce destination compatibility and avoid incomplete published packages.

## Future extensions and boundaries

Collision geometry independent of visual geometry; WMO grouped geometry and doodad references; ADT terrain, water and placements; reusable assets separate from instances. Higher-level world/terrain asset families are proposals to validate against native files. Unreal consumes common C++ assets directly, handles coordinate conversion, material translation and persistent .uasset reuse. In-memory cache is distinct from persistent engine reuse. Verify build/linking, exceptions, RTTI and texture creation in a later integration prototype.

## Open design checkpoints

Diagnostic origin model; generic array interface; resource identity scope; shader semantics/equality/ownership; optional native diagnostics; atomic registration failure handling; loading context/cache ownership; exact canonical coordinates. No new advanced shader calculations, collision parsing, WMO/ADT parsing, animation, glTF exporter or Unreal integration during structural refactoring. Packaging/install/export configuration deferred.

## Validation status

Architecture was conceptually evaluated against existing M2, shared textures, OBJ/glTF, advanced shaders, collision, WMO, ADT, Unreal and regional reconstruction. These are design assessments, not verified implementations. No new compilation or tests were performed while preparing this document.

## Regression infrastructure (implemented in W0)

The test-only `tests/regression/` module provides `wow::regression_support`, canonical checksums, schema-versioned snapshots, capture and comparison utilities, and standalone capture and benchmark executables. `tests/integration/` contains optional real-asset tests. These are consumers of `wow::assets`, not new production dependencies. The target module rules above remain unchanged.

Committed JSON snapshots under `tests/regression/baselines/` preserve native resource identity, geometry, effective ordered render batches, shader and binding semantics, decoded mip pixels and exported package checksums. Native inputs remain outside Git under `resources/models/wow.export/` by default; generated outputs are ignored. Comparisons use the existing production pipeline. Keep baseline files unchanged during behavior-preserving refactoring; intentional changes require explicit review.

Both reference assets passed integration validation, independent capture comparison and byte-identical JSON verification. Debug and Release each passed 1,707 tests (1,705 unit tests and two integration tests), as reported locally. Blender validation and Release timing references are recorded in `RegressionBaseline.md`. These safeguards do not establish that the target architecture is implemented, nor cover every native format or shader. See `RefactoringRoadmap.md` for validation cadence and milestone gates.

## Production migration progress

### W1.1 — Error representation

`wow/core/Error.h` now defines both `ErrorCode` and `Error`; the former `ErrorCode.h` header has been removed. The enum retains its underlying `std::uint32_t` type and ordering. `Error` remains an aggregate with an owning message and optional byte offset, independent of Result. Dedicated tests establish these contracts. Result access policy, diagnostic context and absolute offsets remain separate work packages.

### W1.2 — Result contracts

`Result<T>` retains variant storage and `Result<void>` retains optional storage. All seven accessors check the requested state and invoke `std::terminate()` on invalid access in either build configuration. Operational failures continue to return Error. Termination also terminates the host process. Public factories remain by value; private constructors take rvalue references to avoid intermediate moves. `Result<Error>` and cv-qualified Error specializations are explicitly unsupported. Lvalue access borrows; rvalue access permits transfer without changing the active alternative. Moved-from contents must not be relied upon. Both configurations passed 1,725 tests (user-reported). Exhaustive consumer access verification remains open under F-008.

### W1.3 — Diagnostic context

`wow::core::withContext(Error error, std::string_view context)` is an inline free function in `wow/core/Error.h`. It prepends context followed by `": "` to the message, preserving error code and optional offset. Nested context is supported; the by-value Error parameter permits copying or moving. Domain-specific wrappers may construct prefixes and delegate to the shared helper. Prefer explicit `core::withContext` qualification to avoid ambiguity with local helpers. Preserve existing diagnostic text and const qualification; transfer errors from non-const results when no longer needed. Offset origin changes remain separate under W1.5. Seven new unit tests added; user reported both full suites passing and snapshots unchanged. Expected total: 1,732 tests per configuration.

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
