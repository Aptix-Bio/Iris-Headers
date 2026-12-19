# ARCHITECTURE.md — Iris-Headers: the shared vocabulary of the Iris family

**Status:** decisions answered 2026-11-12 (§4); the plan is ready to build. ArenaClaimQuestion_9
decided 2026-11-26; ContributingPipelineQuestion_10 and LocalRulesQuestion_11 decided
2026-11-27; ReviewItemsPrivateQuestion_14, FileVocabularyHomeQuestion_15,
HeaderHandOverQuestion_16 and TriggerDownstreamQuestion_17 decided 2026-11-28; TileEncodingBlocksQuestion_8 retired 2026-11-28; SlideExtentQuestion_20 decided 2026-11-29; Questions 12 and 13 open. Its two diagrams render with mermaid-cli 12.2.0
(2026-11-12; rechecked 2026-11-26). **Owner:** the maintainer.

Decided 2026-11-12: any change Iris-Headers needs is allowed, because the
repository is being migrated to the most modern design it can take. Its purpose
is a common language shared by the open-source and proprietary projects that
depend on it.

**Renamed 2026-11-24 (decided: the open-source decoder and encoder of slide
files is named Iris-Slide, and the rename covers every repository):** the library is Iris-Slide, at `Aptix-Bio/Iris-Slide`. Its
headers are `IrisSlideCore.hpp` and `IrisSlideTypes.hpp`, its namespace
`IrisSlide`, its error codes `IrisSlide::SlideError` under
`Iris::Domain::IRIS_SLIDE`. The entries below dated before the rename keep the
file names and identifiers they were written with (`IrisCodecCore.hpp`,
`IrisCodecTypes.hpp`, `IrisCodec::`, `IRIS_CODEC`); their prose names the library Iris-Slide.

This document is the design contract: the purpose, what the repository held when the plan was
written, the target, and the decisions and open questions. The work that carries it out, the
requirements it implies and the record of mistakes and their guards are kept privately by the
maintainers (decided 2026-11-27, LocalRulesQuestion_11); their IDs appear here, in the code and in
pull requests. The rules a pull request is held to are [CONTRIBUTING.md](../CONTRIBUTING.md), and
the pipeline's are [PIPELINE.md](PIPELINE.md). Moved here on 2026-11-26 from the repository's
single plan file (DevelopmentLayout_7); git history keeps that file.

---

## 0. How to read this document

| Section | What it settles |
|---|---|
| §1 Purpose | what Iris-Headers is for, and which way its dependencies point |
| §2 What is there today | the findings of 2026-11-12, each with its evidence, and who includes what |
| §3 Target | the narrowed vocabulary (diagrams), what leaves and where it goes, what stays and how it is modernized |
| §4 Decisions and questions | every question with its dated answer, and the questions still open |

---

## 1. Purpose

Iris-Headers is the shared vocabulary of the Iris family: the types that the
open-source tools (Iris-File-Extension, Iris-Slide; MIT) and Aptix's
proprietary software all speak, so a `Result`, a `Buffer` or a tile
index means the same thing on both sides of a call. The dependency points one
way: proprietary code depends on this MIT repository, and nothing proprietary
flows into it.

That purpose is sound. What the repository holds today mixes it with three
other things, and its types predate the style rules the family now follows.
This plan narrows the repository to the vocabulary, modernizes those types,
and releases them by tag, without breaking a consumer at any step.

## 2. What is there today (read 2026-11-12, `ryanlandvater/Iris-Headers` at `0ba637d`)

| Finding | Evidence | Why it matters |
|---|---|---|
| **The old viewer API lives here.** `IrisCore.hpp` declares IrisV2's engine API: `create_viewer`, `viewer_open_slide`, `viewer_engine_translate`, `viewer_engine_zoom`, `viewer_annotate_slide`; `IrisTypes.hpp` holds their info structs and the `Viewer` and `Slide` handles | `include/IrisCore.hpp:37–117`, `include/IrisTypes.hpp:219–300, 353, 424–` | The viewer's API belongs to the viewer. The viewer replaced it with a lifecycle API plus bridge messages, so this copy is stale, and it places a product API in an MIT repository |
| **Engine and binding internals live here.** `priv/IrisCoreVulkan.hpp` includes Vulkan, MoltenVK and VMA headers; `priv/IrisCorePython.hpp` holds Python glue | `priv/IrisCoreVulkan.hpp`, `priv/IrisCorePython.hpp` | A vocabulary that pulls in a graphics API cannot be included by a consumer that does not use it |
| **The codec's API lives here.** `IrisCodecCore.hpp` and the handle part of `IrisCodecTypes.hpp` (`Context`, `Slide`, `Cache`, `Encoder`) are Iris-Slide's public API | `include/IrisCodecCore.hpp`, `include/IrisCodecTypes.hpp:46–82` | A codec API change forces a vocabulary release |
| **A name collision with a consumer.** `IrisCodecTypes.hpp` declares `Iris::Instance`, `Iris::Device` and `Iris::Queue` as `shared_ptr` aliases of IrisV2's internals; a proprietary consumer defines `Iris::Device` as a class | `include/IrisCodecTypes.hpp:31–35` | That consumer cannot include the codec's headers for its CPU decode path |
| **Other repositories' version pins live here.** `cmake/dependencies.cmake` pins the Vulkan SDK, VMA, GLM, pybind11, Highway, zlib-ng, libpng, libjpeg-turbo, libavif, libdicom and OpenSlide for every consumer | `cmake/dependencies.cmake` | Every one of those is Iris-Slide's dependency (Highway also serves `IrisSIMD.cpp`); bumping one releases the vocabulary |
| **Weak types.** `LayerIndex`, `TileIndex` and `ImageIndex` are all `uint32_t` aliases, so one passes where another is expected without a diagnostic | `include/IrisTypes.hpp:105–107` | The family's style guide requires strong index types (Typing) |
| **`Result` is a flag and a string.** An unscoped `ResultFlag` bit field; conversion to `bool` is true for a warning; `operator==` against `bool`; the default constructor is not `noexcept`; parameters named `__f` and `__s` | `include/IrisTypes.hpp:113–164` | The family's errors carry a domain, a code, the offending value and the place of failure (style guide, Errors); identifiers with a double underscore are reserved to the implementation in C++ |
| **`IRIS_EXPORT` has two states where it needs three** (exporting, importing, static); unscoped `enum IRIS_EXPORT` declarations, where the attribute has no effect | IFE's notes to this repository, item 5; `include/IrisTypes.hpp:113` | `LNK2019` and `C2491` on Windows static builds, which IFE works around |
| **Inconsistent naming and guards.** `Create_strong_buffer`, `Wrap_weak_buffer_fom_data` (sic) beside snake_case; guards `IrisQueueV2_h`, `IrisBuffer_hpp` | `include/IrisCore.hpp:159–250`; the maintainer's working notes | The family style guide: `snake_case` functions |
| **No releases, two homes.** No tags; `IrisDigitalPathology/Iris-Headers` (the canonical repository, `5e91221`) and `ryanlandvater/Iris-Headers` (the development fork, 7 commits ahead) diverge; consumers fetch `main` | `git tag` empty; `cmake/dependencies.cmake` header ("track their owner's tips"); IFE `CMakeLists.txt:84–120` | A consumer cannot pin a release; one consumer pins the fork's commit today |
| **No CI.** Nothing compiles these headers, alone or against a consumer | the downstream-drift sketch in the maintainer's working notes | Every change below needs a safety net first |
| **Open format facts from IFE 1.1** (from IFE's notes to this repository, a working file kept outside it; each fact is restated here). `LayerExtent::zPlanes`, `Metadata::micronsPerPlane`, the clinical metadata range, and the `AV1` encoding (`UASTC` and `XUASTC` retired 2026-11-28, TileEncodingBlocksQuestion_8) | IFE's notes to this repository, item 1–3 | Parked as workarounds in IFE |

Who includes what, today:

| Header | IFE | Iris-Slide | A proprietary consumer (planned) |
|---|---|---|---|
| `IrisTypes.hpp` (`Result`, `Buffer` handle, extents, annotations, formats) | yes | yes | yes |
| `IrisCodecTypes.hpp` (slide metadata, encodings, images; codec handles) | yes | yes | for its CPU decode path |
| `IrisCodecCore.hpp` (codec API) | — | yes | for its CPU decode path |
| `IrisCore.hpp` (IrisV2 viewer API, Buffer functions) | — | yes (Buffer functions) | — |
| `priv/IrisBuffer.hpp`, `IrisQueue.hpp`, `IrisAsync.hpp` | — | yes | yes |
| `priv/IrisMemory.hpp` | yes | — | — |
| `priv/IrisSIMD.hpp` | — | yes | — |
| `priv/IrisCoreVulkan.hpp`, `IrisCorePython.hpp` | — | `IrisCoreVulkan.hpp` | — |

*Amended 2026-11-27 (EncoderSurface_5.6):* the table above keeps the names it was read with.
`IrisCodecTypes.hpp` and `IrisCodecCore.hpp` are now `IrisSlideTypes.hpp` and `IrisSlideCore.hpp`
(renamed 2026-11-24); `IrisSlideTypes.hpp` carries the encoder's `EncoderDesc`, `EncoderState` and
`EncoderProgress`, and `IrisSlideCore.hpp` its five calls (`create_encoder`, `dispatch_encoder`,
`encoder_progress`, `interrupt_encoder`, `encoder_output_name`), which replace
`EncodeSlideInfo`, `EncodeStreamInfo`, `EncoderStatus`, `EncoderDerivation` and the earlier
encoder calls. IFE includes `IrisSlideTypes.hpp` and uses none of the encoder's types.

*Amended 2026-12-14 (EncoderApiMoved_3.8, decided that day by the maintainer: the encoder's API belongs to Iris-Slide):*
the encoder's types (`EncoderDesc`, `EncoderState`, `EncoderProgress`, `Quality`, `Subsampling`, `Effort`,
`TileWriteOrder` and their defaults), its `Encoder` handle and its five calls leave this repository for Iris-Slide, the
one repository that uses them, as §4 asks of a single library's descriptor.

*Amended 2026-12-10 (ZPlanes_5.1):* `LayerExtent::zPlanes`, one of the parked format facts above,
is a member of `include/IrisTypes.hpp`: a `uint16_t`, as wide as the file's `Z_PLANES`, 1 for a
single-plane layer, written by the slide's opener from the tile table for a local and a remote
slide alike, so a reader learns a Z-stack's planes from the extent before any tile is read. IFE's
parallel `TileTable::planes` can fold into it.

## 3. Target

```mermaid
flowchart LR
    subgraph HDR["Iris-Headers (MIT): the vocabulary"]
        V["Iris/Vocabulary/<br/>Result · Version · strong indices<br/>Extent · LayerExtent · Format<br/>Annotation types"]
        F["Iris/Format/<br/>slide metadata · tile encodings<br/>associated images"]
        R["Iris/Runtime/ (libraries)<br/>Buffer · Queue · Async · MemoryArena"]
        S["Iris::SIMD (Highway)<br/>tile kernels<br/>(amended 2026-12-14)"]
    end
    IFE["Iris-File-Extension (MIT)"] --> V & F & R
    SLIDE["Iris-Slide (MIT)<br/>+ its codec API, GPU context,<br/>dependency pins"] --> V & F & R & S
    HTJ2K["Iris-HTJ2K (MIT)<br/>the HTJ2K codec"] --> V
    SLIDE --> HTJ2K
    SCAN["a planned open-source<br/>scanner library"] -.-> HTJ2K
    VIEWER["a proprietary viewer (Aptix)<br/>+ its own viewer API"] --> V & F & R
    VIEWER --> SLIDE
    SLIDE --> IFE
```

What leaves, and where it goes:

| Leaves | Goes to | Because |
|---|---|---|
| `IrisCore.hpp` viewer API, viewer info structs, `Viewer` and `Slide` handles | the viewer's own repository (rewritten to its lifecycle API), deleted here | the viewer owns its API |
| `priv/IrisCoreVulkan.hpp`, `priv/IrisCorePython.hpp` | Iris-Slide (its GPU context) and the viewer (its bindings), whichever still needs them | engine and binding internals |
| Codec handles and API (`Context`, `Slide`, `Cache`, `Encoder`, `IrisCodecCore.hpp`) and the `Iris::Instance` / `Device` / `Queue` aliases | Iris-Slide, under `IrisCodec::` | removes the collision with a consumer's `Iris::Device` class |
| `cmake/dependencies.cmake`, ~~`priv/IrisSIMD.hpp`, `src/IrisSIMD.cpp`~~ | Iris-Slide | they are the codec's dependencies ~~and kernels~~ |

*Amended 2026-12-11 (VocabularyScopeQuestion_1, answered in §4 on 2026-11-12, amended here; Htj2kTransforms_10):* `Iris::SIMD` stays here. Its
kernels are shared by two codebases, Iris-Slide and a planned open-source scanner library, which both
read and write HTJ2K (ITU-T T.814), so they meet this section's rule: what two or more repositories
use. The HTJ2K codec's CPU kernels live in `Iris::SIMD`, in Highway, in `priv/IrisSIMDHtj2k.hpp` and
`src/IrisSIMDHtj2k.cpp` (CONTRIBUTING.md rule 14: their own source and test target); the first are
the reversible 5/3 wavelet and the reversible colour transform, exact against T.800's equations,
tested here on every CI cell (PIPELINE.md rule 4); Iris-Slide, which links OpenJPEG, compares them
with it as a second implementation. No
consumer reads HTJ2K through a scalar codec: the CPU path is these kernels. `cmake/dependencies.cmake`
still moves. *Amended 2026-12-14 (KernelsRemoved_10.10):* the HTJ2K kernels left for Iris-HTJ2K
(Aptix-Bio/Iris-HTJ2K) on 2026-12-12, which Iris-Slide now pins, so `priv/IrisSIMDHtj2k.hpp`,
`src/IrisSIMDHtj2k.cpp` and `tests/simd_htj2k_test.cpp` are removed here; `HeadersError`'s
`SIMD_INVALID_ARGUMENT` and `SIMD_ALLOCATION_FAILED` stay, the codes Iris-HTJ2K's kernels return. `GPU_ALLOCATION_FAILED` joins them (2026-12-19): a GPU device's memory or object that could not be allocated, which Iris-HTJ2K's device contract has a device return (Iris-HTJ2K's pull request 2) and Iris-Slide's adapter of that contract will return in its next pull request, so an allocation on a GPU is told apart from a kernel's working memory on the CPU.

What stays, modernized:

```mermaid
classDiagram
    class Result {
        +Severity severity
        +Domain domain
        +uint32_t code
        +string message
        +Location where
        +succeeded() bool
        +failed() bool
        +is_warning() bool
    }
    class Severity {
        <<enumeration>>
        SUCCESS
        WARNING
        FAILURE
    }
    class Domain {
        <<enumeration>>
        IRIS_HEADERS
        IRIS_FILE_EXTENSION
        IRIS_SLIDE
        IRIS_CORE
    }
    class StrongIndex~Tag~ {
        +uint32_t value
        +operator<=>()
    }
    class LayerIndex
    class TileIndex
    class PlaneIndex
    Result --> Severity
    Result --> Domain
    StrongIndex <|-- LayerIndex : Tag = Layer
    StrongIndex <|-- TileIndex : Tag = Tile
    StrongIndex <|-- PlaneIndex : Tag = Plane
```

- **`Result`** (ResultShapeQuestion_3, answered): a scoped `Severity` replaces the bit field;
  `Domain` says which project's code it is (its members are those of `include/IrisTypes.hpp`),
  and `code` is that project's own
  error enumeration, so each consumer keeps its own error families and the codec keeps its own
  without this repository knowing either;
  `message` carries the offending value; `where` is an `Iris::Location`, the
  file and the line of the call that made it, filled at the failure (amended
  2026-11-30, ResultLocationFileAndLine_4.16: a `std::source_location` also
  records the calling function's full signature, which every binary making a
  `Result` then carries per call site, and no consumer reads it). `[[nodiscard]]` on every function returning it, no
  conversion to `bool` (callers write `succeeded()` or `failed()`), every
  member `noexcept`. `std::expected` would be the natural carrier for a value
  or an error, but it needs C++23 and the family builds C++20 (measured
  2026-11-12: Apple clang 21 defines `__cpp_lib_expected` only under
  `-std=c++23`); a consumer's completions already pass `(Result, T)`.
- **Strong indices**: one `StrongIndex<Tag>` template, so `LayerIndex`,
  `TileIndex`, `PlaneIndex` and `ImageIndex` cannot be mixed; the raw number
  only at the wire, through `value`.
- **Scoped enumerations** for `Format`, `AnnotationTypes`, `Encoding`,
  `MetadataType`, `ImageEncoding`, `ImageOrientation`, and the generated
  constants named from IFE's `spec/ife_constants.json`, so the file format
  stays the one source of each value (the style guide's named-values rule).
- **`IRIS_EXPORT` with three states** (export, import, static), as IFE's
  `IFE_Export.hpp` already does; no export attribute on an enumeration.
- **Libraries instead of loose sources**: `Buffer`, `Queue`, `Async` and
  `MemoryArena` become static library targets in CMake and Bazel
  (`iris_headers_runtime`), so a consumer links them instead of compiling
  `src/*.cpp` itself (the `README.md` already promises this).
- **The arena's claim** (ArenaClaimQuestion_9, decided 2026-11-26): `MemoryArena` regains the
  write head and the compare-and-swap claim of a slice that were left behind when it was
  extracted from FastFHIR's arena, and the stream head for streams of unknown length, so every
  Iris repository that writes into an arena claims through one routine (ArenaClaim_8).
- **Layout** under `include/Iris/` with `#pragma once`, one header per type
  family, `snake_case` functions, no reserved identifiers.

## 4. Decisions and questions

Each question has a proposal and its dated answer; the last column names the work that carries
it out (an item of the work breakdown, kept privately). An answer changes only by a dated
amendment in its row.

| Q | Question | Proposal | WBS |
|---|---|---|---|
| VocabularyScopeQuestion_1 | Narrow Iris-Headers to the shared vocabulary (§3), moving the viewer API to the viewer and the codec API, GPU context, SIMD kernels and dependency pins to Iris-Slide? | **Answered 2026-11-12: narrow it**, as proposed. Only the common language stays, so a change to one project's API never releases the others' vocabulary. *Amended 2026-12-11:* `Iris::SIMD` stays, since Iris-Slide and a planned scanner library both use its HTJ2K kernels (§3). *Amended 2026-12-14 (KernelsRemoved_10.10):* the HTJ2K kernels left for Iris-HTJ2K, which Iris-Slide pins, so the 2026-12-11 amendment is withdrawn for them; `Iris::SIMD` keeps its tile kernels, and `HeadersError` keeps `SIMD_INVALID_ARGUMENT` and `SIMD_ALLOCATION_FAILED`, which Iris-HTJ2K's kernels (`include/IrisHtj2k.hpp`, `src/IrisHtj2kDecode.cpp`) and Iris-Slide's open GPU device (`src/IrisSlideGpuDevice.cpp`) both return (Vocabulary_07). *Amended 2026-12-19:* Iris-Slide's use of the codes is its adapter of Iris-HTJ2K's device concept on its Vulkan video device (`src/video-ext/IrisSlideVideoHtj2k.hpp`), which took the open GPU device's place; it returns `SIMD_INVALID_ARGUMENT` for a request no stage may make. A GPU device's memory or object that could not be allocated takes a code of its own, `GPU_ALLOCATION_FAILED` (Vocabulary_08, decided 2026-12-19 by the maintainer), so a caller told `SIMD_ALLOCATION_FAILED` knows a kernel's working memory on the CPU failed; Iris-HTJ2K's device contract is to have a device return it for a buffer it cannot make, its tests' Vulkan device first (Iris-HTJ2K's pull request 2), and Iris-Slide's adapter will return it from its next pull request, until which the adapter returns `SIMD_ALLOCATION_FAILED` | Narrow\_3 |
| CanonicalHomeQuestion_2 | Which repository is canonical, and how are releases made? | Proposed: the IrisDigitalPathology repository canonical, transfer to Aptix later. **Answered 2026-11-12: move to Aptix now**, before the first tag, and keep it **public under MIT** (follow-up, same day), so IFE, Iris-Slide and community users fetch it without credentials and nothing proprietary enters it. `Aptix-Bio/Iris-Headers` becomes canonical; `ryanlandvater/Iris-Headers` stays the development fork that IFE's fork-mirroring fetches; releases are signed SemVer tags on `Aptix-Bio/Iris-Headers`, and each consumer pins a tag and its hash. A transfer redirects the old URL for links, `git clone`, `fetch` and `push`, until a repository is created at the old location, which deletes the redirect ([GitHub, transferring a repository](https://docs.github.com/en/repositories/creating-and-managing-repositories/transferring-a-repository), read 2026-11-12); so nothing is ever created at `IrisDigitalPathology/Iris-Headers` again, and consumers move to the new URL in their next pull request | Release_2 |
| ResultShapeQuestion_3 | `Result`'s new shape: `Severity` + `Domain` + project code + message + `source_location` (§3)? | **Answered 2026-11-12: as proposed**, with `succeeded()` / `failed()` and no conversion to `bool`, `[[nodiscard]]`, every member `noexcept` | ResultRedesigned_4.1 |
| BreakingReleaseQuestion_4 | One breaking release (2.0.0) with every consumer moved in step, or a release that deprecates first and removes in the next? | **Answered 2026-11-12: one breaking release**, as proposed; the downstream build (SafetyNet_1) proves each consumer before the tag, and no deprecation shim is written | BreakingRelease_6.1 |
| StrongIndicesQuestion_5 | Strong indices for `LayerIndex`, `TileIndex`, `ImageIndex`, plus `PlaneIndex` (Z-stacks)? | **Answered 2026-11-12: strong indices**, one `StrongIndex<Tag>` template, as proposed; IFE's generator emits them | StrongIndices_4.2 |
| MemoryArenaQuestion_6 | Does `MemoryArena` (from FastFHIR) stay here? | **Answered 2026-11-12: it stays**, in the `iris_headers_runtime` library with Buffer, Queue and Async, since IFE and Iris-Slide both need it and IFE cannot depend on the codec | RuntimeLibraries_4.5 |
| TileEncodingAv1Question_7 | What does tile encoding value 3 hold, AVIF or AV1? | **Decided 2026-11-25: AV1.** `TILE_ENCODING_AVIF = 3` becomes `TILE_ENCODING_AV1 = 3`: a bare AV1 sequence in the Low Overhead Bitstream Format of the [AV1 bitstream specification](https://aomediacodec.github.io/av1-spec/) (read 2026-11-25), one shown frame per focal plane, a single-plane tile one key frame, with no container. `CACHE_ENCODING_AVIF` follows as `CACHE_ENCODING_AV1`, since a cache entry holds a tile in a tile encoding. No .iris file in use carries AVIF tiles, so the value is reassigned without an alias. `IMAGE_ENCODING_AVIF` (associated images) and the libavif pin stay. IFE makes the matching spec change | TileEncodingAv1_5.4.1 |
| TileEncodingBlocksQuestion_8 | Which values hold the GPU block-compressed tile encodings, and does the cache mirror them? | **Decided 2026-11-25: `TILE_ENCODING_UASTC = 4` and `TILE_ENCODING_XUASTC = 5`**, after AV1, matching IFE's `tile_encodings` 1.1. Each tile byte-stream is bare: under UASTC one Zstandard frame of the tile's 16-byte UASTC LDR 4x4 blocks in raster order ([UASTC LDR 4x4 specification](https://github.com/BinomialLLC/basis_universal/wiki/UASTC-LDR-4x4-Texture-Specification), [RFC 8878](https://www.rfc-editor.org/rfc/rfc8878)); under XUASTC one XUASTC LDR bitstream ([XUASTC LDR specification v1.0](https://github.com/BinomialLLC/basis_universal/wiki/XUASTC-LDR-Specification-v1.0), marked preliminary by its authors); one plane and one mip level each, all read 2026-11-25. **The cache does not mirror them:** `CACHE_ENCODING_LZ` and `CACHE_ENCODING_NO_COMPRESSION` already hold 4 and 5, and mirroring would renumber both; whether the cache needs block-compressed members is Iris-Slide's. IFE owns the open items: where a stream records its mip levels, XUASTC's footprint and its bitstream's stability. *Retired 2026-11-28 (BlockEncodingsRemoved_5.11):* no file stores a GPU block encoding, since neither UASTC nor XUASTC reaches JPEG's size at the same quality on tissue: measured 2026-11-28 through Iris-Slide's encoder on its decode goldens' window, at JPEG q90's PSNR, XUASTC 4x4 takes 1.8 times JPEG's bytes and UASTC 2.9 times, and no UASTC setting reaches JPEG q90's size. Both values leave `Iris::Encoding`, with the cache's note on them, and 4 and 5 are undefined, as 0 (`TILE_ENCODING_UNDEFINED`) is, an invalid encoding a reader refuses, as IFE's `tile_encodings` defines every value it does not list once Aptix-Bio/Iris-File-Extension#17 merges after this change; the cache keeps `CACHE_ENCODING_LZ` and `CACHE_ENCODING_NO_COMPRESSION` at 4 and 5, so no cache value moves | TileEncodingBlocks_5.4.2, BlockEncodingsRemoved_5.11 |
| ArenaClaimQuestion_9 | Do the arena's write head and its claim of a slice return to Iris-Headers? | **Decided 2026-11-26: yes, beside `Iris::Memory`** (`priv/IrisMemory.hpp`), complete enough that no Iris repository reads FastFHIR for it: the write head, the compare-and-swap claim of a slice (load, bounds check, compare-and-swap, commit) and its commit, ported from FastFHIR's arena (`Memory_t::claim_space`), which `MemoryArena` was extracted from without them (`src/IrisMemory.cpp:12`). The stream head (`Memory::StreamHead`, for streams of unknown length) is ported too. Its readers: a slide reader that reserves a range reply's known length before sending the request, so every request in flight writes into its own slice and no writer waits; and IFE's Builder, which claims through it in place of its own bump (`Builder_t::claim`). One change in the port: FastFHIR's `claim_space` parks every other claimer on the stream's lock bit (`head.wait`, FastFHIR `src/FF_memory.cpp:413-444`), which the style guide's rule that nothing on a hot path waits forbids, so a claim made while a stream holds the head fails at once with a named result and the claimer moves on; that change is confirmed at ArenaClaim_8's VERIFY | ArenaClaim_8 |
| ContributingPipelineQuestion_10 | Does Iris-Headers gain a `CONTRIBUTING.md` and a `development/PIPELINE.md`? | Its pipeline facts (the workflows, the `cmake -P` scripts, the settings `trigger-downstream` needs, the review workflow's safety properties) were spread over the comments of `.github/workflows/` and `cmake/` and the work breakdown. Proposed: write both in one later package, `PIPELINE.md` as numbered rules taken from those comments, `CONTRIBUTING.md` as this repository's own rules. **Decided 2026-11-27: both, written in DevelopmentLayout_7**, so that a contributor reads this repository's own rules in it while the family's general conventions are kept privately: [CONTRIBUTING.md](../CONTRIBUTING.md) holds the rules a pull request is held to, numbered, as facts of this codebase, and [PIPELINE.md](PIPELINE.md) the pipeline's numbered rules | PlansPrivate_7.4 |
| LocalRulesQuestion_11 | Do `development/style_guide.md` and `development/ci_runners.md` stay in this repository? | The review bot read only files of this repository (`.github/review/rubric.toml`, `reference_files`), and these two were its copy of the family's rules, adopted 2026-11-24. **Decided 2026-11-27: both leave this repository**, so that a public repository carries no copy of the family's internal development rules; they are removed in the pull request that moves the review bot's pin to a bot that loads the shared rules from its own private checkout, and they stay until then because the rubric's `reference_files` names them and the bot fails a review when one is missing. *Amended 2026-11-27:* they are removed in DevelopmentLayout_7, and the work breakdown, the requirement rows and the errata leave with them, kept privately with the family's conventions; the rubric names the shared rules and those three files by file name alone (`shared_reference_files`, `plan_reference_files`, `plan_excerpt_files`), and the bot's pin moves to the bot that reads them in the same pull request | PlansPrivate_7.4 |
| FileVocabularyHomeQuestion_15 | Where does the vocabulary of what an Iris file holds live, now that Iris-File-Extension writes it to disk and may not depend on Iris-Slide? | **Decided 2026-11-28: `include/IrisFileTypes.hpp`, namespace `Iris`**, holding `Encoding`, `MetadataType`, `Attributes`, `Metadata`, `ImageEncoding`, `ImageOrientation`, `AssociatedImageInfo`, `Offset` and `Size`, moved unchanged from `IrisSlideTypes.hpp`, so that Iris-File-Extension and Iris-Slide share it without either depending on the other; `static_assert`s hold the on-disk widths | FileTypesShared_3.5 |
| HeaderHandOverQuestion_16 | How do consumers move to the new header without a release that breaks them? | **Decided 2026-11-28: three steps.** First an additive pull request here, in which the `IrisSlide::` names alias the `Iris::` ones and `IrisSlideTypes.hpp` and `IrisSlideCore.hpp` stay; then each consumer moves to the `Iris::` names on its paired branch of the same name; last a removal pull request here deletes the two headers, after every consumer's move has merged, so the `downstream` cells stay green against every consumer's `main` throughout. The aliases live only on untagged `main` commits, and the one breaking release, 2.0.0, carries none | FileTypesShared_3.5, DeadCodeRemoved_3.6 |
| ReviewItemsPrivateQuestion_14 | Where are this repository's own review items kept? | **Decided 2026-11-28: privately, with its plans**, so that a merged pull request cannot remove the items it is judged by; `.github/review/rubric.toml` holds the shared items' guidance and none of this repository's own items, and the review bot's pin moves to a governance commit that loads them. HeaderHygiene folds into HeadersAbiStability, which holds its rule, so the bot judges that rule once. Amends LocalRulesQuestion_11 | GovernancePinAddenda_7.6 |
| TriggerDownstreamQuestion_17 | Does a merge here start each consumer's own CI? | `trigger-downstream.yml` needed a GitHub App that was never created, so it failed on each of the 14 merges from 2026-11-14 to 2026-11-28. With the App it would still have failed: Iris-File-Extension's `ci.yml` has no `workflow_dispatch`, Iris-Slide no longer has the three workflows it named, and neither declares the `iris_headers_ref` input (read 2026-11-28). **Decided 2026-11-28: no, the workflow is deleted**, because the `downstream` cells already build both consumers against every change and every push to `main` without a secret, and the App's write token over two repositories would be one more credential to guard. The compilers the cells lacked are added in the same change, so they fail before a merge: GCC on Linux and MSVC's `cl` on Windows for the headers, the type tests and Iris-File-Extension. What no cell here covers is left to each consumer's own CI: Iris-File-Extension's Bazel, Xcode-generator, sanitizer, Emscripten and s390x jobs, which meet a header change on its next run because it fetches `main`; and Iris-Slide's encoder, tests, Windows, arm64 Linux and JavaScript builds, which meet it when Iris-Slide moves its pin. Amends the 2026-11-12 decision that a merge starts each consumer's own CI | TriggerDownstreamRetired_1.6 |
| SlideTileErrorQuestion_18 | Which code does Iris-Slide's tile read return when a tile cannot be read or decoded? | **Decided 2026-11-28: `SlideError::TILE_UNREADABLE`**, appended after `REMOTE_VALIDATION_FAILED`, so no value a caller compares with changes (HeadersAbiStability), its message naming the tile and the reason. The tile read returns a `Result` where the earlier read returned a null buffer. One repository uses it, so the addition is an exception to VocabularyScopeQuestion_1's rule of two uses, granted by the maintainer the same day: `SlideError` is Iris-Slide's enumeration and leaves with `IrisSlideTypes.hpp` in HeaderHandOverQuestion_16's removal step, and until then a code Iris-Slide returns has to be declared here | SlideTileError_5.8 |
| SlideExtentQuestion_20 | Which layer do `Extent::width` and `height` describe? | **Decided 2026-11-29: the slide's size in pixels at its highest-resolution layer**, as the Iris File Extension defines `TILE_TABLE.X_EXTENT` and `Y_EXTENT`, which a reader returns as the extent, so a slide's size and its slide space are measured at the same layer. The comment had said the lowest-power layer, the one a viewer shows first, as Iris's earlier encoder wrote it; Iris-Slide's encoder wrote the lowest layer too, until its fix of 2026-11-29, which writes the full resolution. No member, value or layout changes | ExtentFullResolution_5.12 |

### Open questions

| Q | Question | Facts | Proposal | WBS |
|---|---|---|---|---|
| ArenaClaimAlignmentQuestion_12 | Does the claim take an alignment? | A slide reader's storage policies align a reply's slice (4 KiB pages; whole sectors for Windows unbuffered reads); FastFHIR's `claim_space(bytes)` and IFE's `Builder_t::claim(bytes)` take a size only | Not proposed here; settled before WriteHeadClaim_8.1's red step | ArenaClaim_8 |
| ArenaHeadPlacementQuestion_13 | Where does the write head live? | FastFHIR keeps it inside the mapping (`m_head_ptr`, the arena's first bytes, so a file-backed arena carries its own head); IFE's Builder keeps it as a member atomic beside its `Iris::Memory`; `Iris::Memory` reserves no header bytes today | Not proposed here; settled before WriteHeadClaim_8.1's red step | ArenaClaim_8 |
