# Daily GitHub publication

Destination: https://github.com/wigwoo1/SFM1-64-Bit (public, main branch).

The application is incomplete. Keep publication separate from feature development.
Original SFM files on F: are read-only. Do not upload the entire workspace.

1. Read state.json, inspect remote main, and compare current editor dependency
   hashes to docs/build-status.json. Rebuild work/build_sfm64_editor_x64.cmd if an
   editor dependency changed. Preserve the last published binary if build fails.
2. Run prepare_public_snapshot.py with the workspace Python. It stages explicitly
   allowlisted source and licensed C Vulkan headers/LZMA source, checks the editor
   include graph, builds a deterministic ZIP, verifies ZIP contents, and creates
   payloads/tree-N.json plus prepared.local.json. Review its exclusions and diff.
3. Review added/changed files for credentials and source provenance. Reject extra
   original assets, copied DLLs, sessions, memory/disassembly dumps and native
   instruction arrays. Do not relax the allowlist automatically.
4. Upload changed text batches through GitHub create_tree(content entries), using
   the preceding temporary tree as base. Upload large files via create_blob with
   base64 and add their returned Git blob SHAs. These temporary trees are not
   visible on main until committed. Rebase the staged changes on current main's
   tree to preserve remote-only files. Do not force-push or delete remote files.
5. Create a commit with the inspected current main as parent. Update main with
   expected_sha matching that parent and force=false. A mismatch requires a fresh
   read/review; never bypass it. Never print credentials.
6. Fetch the recursive remote tree and compare every manifest path's mode/type
   and Git blob SHA to the bytes in stage (Git hash is SHA1 of 'blob N\0'+bytes).
   Verify the actual branch head, experimental build blob and public visibility.
   Only then write state.json with commit, tree, files SHA256s and verified time.
   Keep a local receipt. Do not report uploaded objects as a successful publish
   until main points to the verified commit.
7. The daily automation checks at 9 AM America/Indianapolis. It updates the real
   sync-check timestamp even without source changes, and preserves identical
   binary ZIPs. It requires the local computer/Codex/workspace/connection online.

Use the connected GitHub tool APIs if local Git authentication is absent. Large
local JSON batches can be read with node_repl fs and passed directly through
functions.exec to tools without printing the full source/binary data to chat.
GitHub releases are not exposed by the current connector; the current build ZIP
is versioned at downloads/sfm64-experimental-windows-x64.zip instead.

For a required publication rebuild, use a fresh output directory with
`work/build_sfm64_editor_x64.cmd outputs/publication-editor-x64-<timestamp>`.
Then pass that directory to `prepare_public_snapshot.py --build-directory`.
This packages the actual isolated build without replacing the canonical editor
or changing feature-test checkpoints. The option accepts workspace outputs only.
Record its exit status, architecture checks and compiler warnings in the local
publication receipt. A successful compile alone does not establish visual parity.

The runtime ZIP must include the owned `shaders/` directory beside the editor.
`work/editor_shader_manifest.txt` explicitly lists the project-authored HLSL
sources and compiler profiles. The complete editor build compiles them with
DXC. `editor_runtime_package.py` validates those SPIR-V artifacts and packages
only their listed names and the fixed editor/documentation files. It never
copies Valve shader caches or the shader compiler. The snapshot dependency
hashes include these HLSL sources, local includes, and build manifest/scripts,
so a shader source change requires a rebuild. A missing shader or mismatch
between the renderer references and manifest must stop publication.

Files omitted by policy may be required by historical research-oracle tests.
Do not claim the public snapshot includes those proprietary fixtures or that
all tests can run from a clean clone. Do not grant a blanket project license.

## Bounded research correction verified (2026-10-28)

`work/vertexlit_generic_post_blend_candidate.h` and the associated
`probe_vertexlit_generic_preparation.cpp`, `build_vertexlit_generic_preparation.cmd`
and `verify_vertexlit_generic_preparation.py` now have a passing bounded offline
comparison. The incorrect expected-result variable and missing flashlight gate
were corrected. Four fresh warning-free builds passed; 6,204 cases match the
original x86 prefix, owned x64 helper, and independent prediction, with both
executables repeated. The preceding 5,088-case regression and observer self-test
also pass. Evidence is recorded locally in
`outputs/vertexlit-generic-preparation-correction-20261028/verification-63dui0b0/results.json`.
Historical failed receipts are retained separately.

This verifies 15 selected material locals and three route arguments at the
boundary before static/dynamic rendering, for the documented installed schema.
It does not verify GPU submission, rendered images, full generic-renderer
cleanup, cached contexts, or other shader routes. The helper is not integrated
into the editor; all 313 editor dependencies and its executable are unchanged.
Do not describe this as a verified visual improvement or a completed renderer.
Private reference inputs and traces remain excluded from public publication.

## Prepared runtime package checked (2026-10-30)

The complete editor was rebuilt with all 15 project-authored Vulkan shaders.
The prepared 20-file ZIP was extracted into a separate directory and executed
from an empty working directory. Two noninteractive control-test sequences
passed ten GPU frames: normal startup required no diagnostic environment or
output directory; explicit capture matched the prior verified candidate's
frames 0, 119, and 120 byte for byte. The same 15 compiler warnings remain.
The packager itself does not execute runtime tests; this check follows it.

Tested editor SHA-256:
`d01549900fe244c4fc8c039f75b9b63725e3b0117194881ff96aec606f644db1`.
Tested ZIP SHA-256:
`e02bdbda30c6e75d805f4baf26048bebd2fc524e8bcb3270f1229e21648e8994`.
Original session/gameinfo hashes remained unchanged. Runtime logs and benchmark
captures stay local and are excluded from publication. This establishes this
package's startup and measured pixel regression, not full Source shading,
interactive workflow acceptance, or complete SFM compatibility.

## Current collision research status (2026-11-27)

The current editor package is unchanged by the newly published collision research.
Isolated comparisons cover swept hull BSP traversal, brush contacts/dispatch,
brush-only world composition, displacement tree selection, triangle contacts for
supplied caches, and edge-plane geometry. These do not establish complete world
collision or editor integration.

`work/source_displacement_plane_pool_candidate.h` now requires explicit
permutation data; its incorrect random-generator default has been removed.
Hash, exact/sign lookup, cache IDs and bucket records pass isolated native/x64
comparisons with an identified private table fixture. All 256 published Source SDK
table entries were independently checked against the installed reference.
No Valve permutation table is embedded in project source or the editor package.
Production resource distribution, full cache lifecycle and editor integration
remain unverified. Existing editor runtime is unaffected. Private table fixtures,
failure receipts and native reference dumps remain excluded from publication.


## Prepared displacement sweep composition checked (2026-11-27)

An isolated composed helper now connects generated hull cache data, tree selection
and actual triangle contacts. Fresh warning-free x86/x64 builds each repeated
twice match 41,472 queries over 48 prepared meshes, including complete trace bytes
and closer-hit results. The native oracle executes original geometry/contact
routines with explicit fixed-storage/cache-service adapters; no original code
arrays or permutation constants are added to the public source or editor.

This remains prepared-input collision research. Global cache lifecycle, original
BSP import through this sweep, outer world metadata, full world composition,
stationary dispatch and editor integration are separate gates. All 543 editor
dependencies are unchanged; this is not a new editor build or a demonstrated
benchmark collision improvement. Private reference fixtures and receipts remain
excluded from publication.


## Outer world hull metadata checked (2026-11-27)

The prepared displacement sweep now has an independently verified world metadata
adapter. Fresh warning-free x86/x64 builds, each repeated twice, match all 544
working-buffer bytes for 41,472 cases. Real contacts exercise both material
property choices, retained prior surface information and zero-fraction metadata.
Native leaf-interval argument variations produce identical results. Owned code
uses semantic surface identity; native addresses occur only in the local probe.

World leaf culling/dedup/finish, complete world composition, native global cache
lifecycle, stationary dispatch and editor integration remain unverified. This
research does not change the current editor build. Private reference inputs and
receipts remain excluded from public publication.


## Hull leaf displacement processing checked (2026-11-27)

An isolated hull leaf policy now composes contents filtering, visit suppression,
hull-expanded bounds culling, real displacement contacts and final solid-state
updates. Fresh warning-free x86/x64 builds, each repeated twice, match 30,720
queries including complete working buffers, visit tables and candidate order.
Native bounds/outer-entry observations execute through unchanged routines.

Brush input is empty or a zero-contents record; mixed brush-contact/world traversal
is still unverified. Prepared mesh/cache/cull/material inputs, native global cache
lifecycle, production permutation resource, stationary dispatch and editor
integration remain separate gates. This work does not change the current editor
package or demonstrate a benchmark spawn improvement. Private oracle inputs,
records and native dumps remain excluded from publication.


## Mixed prepared world hull geometry checked (2026-11-27)

The owned swept-box world helper now combines BSP traversal, brush contacts and
real displacement contacts. Fresh warning-free x86/x64 builds, each repeated
twice, match 64,512 controlled queries and final trace/material fields. Native
observations establish both brush-over-displacement and displacement-over-brush
winner changes. A missing default material update on brush solid-exit reset was
identified from native instructions and corrected before final verification.

This is prepared synthetic world geometry equality. Full original BSP loading,
material binding, cache lifecycle/resource distribution, public trace setup and
finish, stationary dispatch, entities/static props and editor integration remain
separate gates. The current editor build is unchanged. Private reference inputs,
failed receipts, native dumps and test records remain excluded from publication.


## Benchmark-backed prepared hull geometry checked (2026-11-27)

The mixed hull query now has an isolated comparison using actual mtt_soldier BSP
brush/node/leaf tables and all 43 imported displacement meshes. Fresh warning-free
x86/x64 builds, each repeated twice, match 16,512 queries across LDR/HDR face modes;
the two modes produce identical trace records. Actual 2,478 texture-info bindings,
87 material identities and merged BSP surface flags are used. Reusable derived
cache/cull/leaf tables were added with explicit permutation input.

Material property numbers are distinguishing test fixtures, not verified original
IMaterial/physics IDs. Native query routines receive prepared tables; this does
not execute the whole original BSP loader or prove public trace setup/finish,
stationary dispatch, cache lifecycle, entity/static-prop filtering, measured spawn
or editor integration. The editor package is unchanged. Original BSP/assets,
permutation data, native dumps and test records remain excluded from publication.


## Prepared public swept-hull trace checked (2026-11-27)

Fresh warning-free x86/x64 builds, each repeated twice, match 19,264 prepared
benchmark queries and 36 independent coordinate-finishing predictions. All 84
public trace bytes plus the displacement marker match, including the retained
brush surface index, asymmetric hull offsets, signed zero, disabled position
output and unavailable world. The previous 16,512-query benchmark regression
was freshly rebuilt and repeated in both architectures with unchanged records.

Original full wrapper/reset/copy/finish and geometry routines execute in the
private reference fixture; work/cache services and material property numbers
are explicitly supplied. No original instruction or lookup-table data is bundled.
This is an isolated prepared swept non-ray boundary, not a demonstrated editor
improvement. Original whole-world loading, stationary dispatch, production cache/
resource lifecycle, effective material properties, entities/static props and
full application compatibility remain unverified. All 543 editor dependencies
are unchanged; the current editor package is retained.


## Stationary hull brush primitive checked (2026-11-27)

Fresh warning-free x86/x64 builds, each repeated twice, match 790,368 cases
against the intact original stationary brush primitive, with no substituted
callees. All 1,866 benchmark brushes are exercised through classified and general
plane routes. Nonzero and asymmetric relative hulls, touching/adjacent outside
positions, bevels, empty brushes and prior metadata are covered. Complete trace
bytes and allowed changes to the native work buffer match; 255,072 box/empty
cases have additional independent interval predictions.

This verifies the brush calculation only. Stationary displacement overlap and
fallback tracing, leaf/world composition, actual spawn behavior and editor
integration remain unverified. Existing point/swept helpers and all 543 editor
dependencies are unchanged. No original instruction/table data, assets, reference
records or disassembly is included in the public source.


## Prepared stationary displacement overlap checked (2026-11-27)

Fresh warning-free x86/x64 builds, each repeated twice, match 233,161 direct
triangle and complete mesh overlap queries. Both benchmark face modes (43 meshes
each) and 16 controlled meshes are covered. Original complete tree/triangle/edge/
plane routines execute without substituted callees. Exact triangle order and
arguments match. Independent flat fixtures validate 1,225 predictions, including
the native plane-side boundary behavior. The owned x64 overlap test needs no
original engine or permutation fixture at runtime.

An earlier private handoff stopped at an early return; it has been corrected to
include the reachable triangle-testing tail through the actual function end.
All previous brush/public-wrapper helpers and all 543 editor dependencies remain
unchanged. This is isolated prepared collision work: normal/ray fallback, full
stationary world composition, actual spawn behavior and editor integration are
still unverified. Original code/table data, assets and reference evidence remain
excluded from publication.


## Stationary hull normal and prepared fallback checked (2026-11-27)

Fresh warning-free x86/x64 test builds, each repeated twice, match 11,200 full
normal-selection cases and 16,512 complete prepared fallback queries. The latter
executes original reset, temporary-ray arithmetic, nested visit setup, mixed hull
world geometry, depth finish and prior-end restoration. Only declared cache
storage/acquire/release services are supplied. All 560 working-buffer bytes match
after private-pointer/surface-name normalization. Independent normal/delta/inverse
predictions, generation rollover, preserved parent visits and LDR/HDR equality
are checked.

The shared hull helper now accepts an explicit displacement visit flag; existing
swept callers default to their previous behavior. Fresh synthetic mixed, benchmark
geometry and public swept-wrapper regressions repeat both architectures and retain
their accepted record hashes. All 543 editor dependencies are unchanged.

This is prepared collision work, not full stationary dispatch or an editor/spawn
improvement. Direct-overlap/fallback policy composition, stationary leaf/world
dispatch, effective material binding, global cache/resource lifecycle and engine/
server filtering remain unverified. Private permutation input is still required
by the isolated hull sweep fixture; none is bundled in public source or editor.


## Prepared stationary displacement dispatcher checked (2026-11-28)

Fresh warning-free x86/x64 test builds, each repeated twice, match 131,868 queries:
125,388 benchmark and 6,480 controlled. Complete working buffers, parent visits,
and exact cull/overlap call order match the intact original dispatcher. Controlled
two-leaf geometry produces 810 positive-solid fallbacks using real brush and
terrain calculations. Independent visit ordering, direct metadata preservation,
controlled normal/cull order and temporary-ray arithmetic checks also pass.

The domain is prepared non-ray work with a nonempty displacement list and finite
centered relative hull bounds. Complete stationary leaf/world/public dispatch,
server spawn, entities/static props/filters, effective material binding and global
cache/resource lifecycle remain unverified. Original instructions/table data and
private fixtures stay excluded. All 543 editor dependencies and its package remain
unchanged; this is not a demonstrated editor improvement or full SFM compatibility.


## Prepared stationary hull leaf checked (2026-11-28)

Fresh warning-free x86/x64 test builds, each repeated twice, match 145,440 complete
leaf queries: 123,840 benchmark and 21,600 controlled. The full original leaf calls
real brush and terrain routines. Working buffers, complete parent visits and exact
brush/cull/overlap call order match. Independent policy replay and controlled box
predictions also pass. Tests cover the stationary rule differences: visit marking
before contents filtering, omission of swept surface exclusion, zero-fraction
termination only after a brush call, and the prior startSolid terrain gate.

This verifies prepared single-leaf processing with nonzero centered hulls. World
leaf selection/solid-leaf fallback, public stationary setup/finish, server spawn,
entities/static props/filters, material/physics binding and global cache/resource
lifecycle remain unverified. No original instruction/table data or private inputs
are bundled. All 543 editor dependencies and its package remain unchanged. This
is not a demonstrated editor improvement or complete SFM compatibility.


## Prepared stationary hull world checked (2026-11-28)

Fresh warning-free x86/x64 test builds, each repeated twice, match 147,240 complete
world queries. The original selector, stationary brush/terrain processing and real
nested fallback execute over prepared benchmark and controlled geometry. Full
working buffers, parent visits, selected/visited leaf order, top node and nested
fallback generations match. Independent selection, solidity-finish, zero-mask
trace and metadata checks pass. A 1,030-leaf fixture checks the 1,024-result cap;
1,080 cases distinguish selected non-solid leaves from those actually visited.

The existing selector is reused; no original instruction/table data is bundled.
Queue overflow and malformed topology remain outside this comparison. Public
stationary trace setup/finish, empty-world return, point-ray routing, engine/server
entities/static props/filters, effective material binding and global cache/resource
lifecycle remain separate gates. All 543 editor dependencies and its package are
unchanged. This is not a demonstrated editor improvement or full SFM compatibility.


## Public stationary hull traces checked (2026-11-28)

Fresh warning-free x86/x64 builds, each repeated twice, match 133,192 prepared
public stationary non-ray hull traces. Original reset/default setup, actual
stationary world collision, optional coordinate finishing and full result copy
execute in the private reference. All 84 public bytes and the separately observed
internal displacement marker match. Independent classification, coordinates,
zero-mask world finish, empty defaults and wrapped/fresh comparisons pass.

Tests retain 33,952 nonzero deltas classified nonswept, cover 11,152 overflowing
initial inverse components, and preserve signed-zero/cancellation results. Empty
worlds return before flag validation. Work/cache storage and material properties
are explicit fixtures; no original code or table data is bundled.

Available-world isRay=true point routing, effective material/physics binding,
loader/global cache lifecycle, server entities/static props/filters and actual
spawn/editor integration remain separate gates. Existing swept/world helpers and
all 543 editor dependencies are unchanged. The existing editor package is retained;
this is not a demonstrated editor improvement or complete SFM compatibility.


## Prepared point-world geometry checked (2026-11-28)

Fresh warning-free x86/x64 builds, each repeated twice, match 109,248 prepared
point-world queries: 66,048 benchmark and 43,200 controlled. Complete working
buffers, parent visits, leaf intervals and actual brush/terrain order match the
intact original routines. Hardware observations execute through original code;
no geometry or storage callee is replaced. Independent brush-policy, preserved
nonswept visits, material/plane metadata, zero-fraction and guard checks pass.

The point walker uses tiny hull extents at axial BSP planes and zero expansion
at oblique planes. Optimized brushes expand relative slabs even for point rays;
the adapter preserves their point solid-exit behavior and original plane/material
data. Actual brush-to-terrain and terrain-to-brush winner transfers are covered.
A fixture node-count binding and missing brush extent expansion were corrected
before final verification. Original instructions/table data and assets are not
bundled; the owned point kernel requires no private permutation table.

This verifies prepared point geometry, not public point setup/finish or stationary
isRay=true dispatch. Effective material/physics IDs, original whole-world loading,
global lifecycle/concurrency, entity/static-prop/filtering, real spawn and editor
integration remain separate gates. All 543 editor dependencies and the existing
experimental package remain unchanged. Full SFM compatibility is incomplete.


## Prepared stationary point dispatcher checked (2026-11-28)

Fresh warning-free x86/x64 builds, each repeated twice, match 60,354 prepared
stationary point-displacement queries. Original direct overlap, normal selection,
fallback and actual point world geometry run without substituted callees or
storage services. Complete work buffers, parent/child visits, normal metadata
and cull/overlap order match. Every 57,514 fallback per native run is observed
entering the original point world route and restoring its prior end/depth.

The shared dispatcher accepts an explicit point flag while preserving its
non-ray default. Tiny nonzero point bounds still permit direct overlap. Tests
cover 2,840 direct contacts, 1,008 real solid fallbacks, generation rollover and
the different overlap/ray effects of runtime flags 4 and 8. Independent visit,
normal, overlap, arithmetic, metadata-preservation and guard predictions pass.
Fresh non-ray dispatcher and public stationary trace regressions repeat both
architectures and retain their accepted complete-record hashes.

This remains prepared single-list collision work. Complete stationary point
leaf/world/public orchestration, effective material/physics binding, original
whole-world loading, global lifecycle/concurrency, entity/static-prop/filtering,
real spawn and editor integration remain separate gates. The primary point
fixture needs no private permutation input; older non-ray regressions retain
their declared private fixtures and cache adapters. No original instructions,
lookup tables, assets or private evidence are bundled. All 543 editor dependencies
and the existing experimental package remain unchanged; full SFM compatibility
is incomplete.


## Prepared stationary point leaves and world checked (2026-11-28)

Fresh warning-free x86/x64 builds, each repeated twice, match 162,288 prepared
queries: 63,720 standalone leaf and 98,568 world calls over benchmark, controlled
and capacity fixtures. Full work buffers, parent/child visits, selected/visited
leaf order, stationary brush order, terrain gates and per-leaf state match the
intact original routines. Lossless child visit records retain generation history.
No original callee, storage service or geometry result is substituted.

The leaf/world bindings forward point mode with their non-ray defaults retained.
Tests include 108,144 tiny nonzero point-classified hulls, multiple nested
fallbacks, the 1,024-leaf selection cap and selected-but-unvisited non-solid
leaves. Independent selection, solidity finish, controlled brush/terrain gates,
zero-mask traces, metadata, visit lifecycle and ray/guard checks pass. Fresh
non-ray leaf, world and public stationary regressions repeat both architectures
and retain their accepted complete-record hashes.

Public stationary point setup/finishing, retained-underflow-delta handling at
that boundary, swept point routing, effective material/physics binding, original
whole-world loading, global lifecycle/concurrency, engine/server entities/static
props/filters, real spawn and editor integration remain separate gates. Primary
point tests need no private permutation/cache resource; older non-ray regressions
retain their declared fixtures/adapters. No original instructions/tables, assets
or private evidence are bundled. All 543 editor dependencies and the existing
experimental package remain unchanged. Full SFM compatibility is incomplete.


## Prepared public stationary point traces checked (2026-11-28)

The recorded component receipt verifies 133,192 prepared public stationary point
traces. Fresh warning-free x86/x64 builds each repeated twice match all 84 public
trace bytes and the separately observed internal displacement marker. Original
reset/setup, stationary geometry, optional coordinate finishing and copying run
with explicit work acquire/release fixtures. Independent coordinate, empty-world,
classification, signed-zero, tiny-hull and retained-delta checks pass. Fresh
stationary and swept non-ray regressions retain their accepted record hashes.

Point execution needs no private hull cache/permutation resource. Effective
material/physics binding, original whole-world loading, production pool lifetime
and concurrency, public swept point routing, entity/static-prop/filtering, real
spawn and editor integration remain separate gates. No original instructions,
lookup tables, assets or private evidence are bundled. All 543 editor dependencies
and the existing experimental x64 package remain unchanged. Full application
compatibility and visual equivalence remain incomplete.


## Prepared public swept point traces checked (2026-11-28)

A separate adapter connects the existing prepared point geometry to the shared
public trace result and coordinate finisher. Fresh warning-free x86/x64 builds,
each repeated twice, match53832 prepared public traces. The original public
wrapper executes reset/setup, actual geometry, coordinate finishing and copying;
only explicitly declared work acquire/release storage services are fixtures.
All84 public bytes and a separately observed internal marker match. Independent
coordinates/defaults/materials, option pairs, signed zero, cancellation and
brush-free analytic terrain predictions pass. The133192-case stationary point
public regression is freshly rebuilt/repeated on both architectures and retains
its accepted full-record hash. Existing geometry/public helpers remain unchanged.

Point primary/regression tests require no private permutation or hull cache.
Material/physics binding, original whole-world loading, global pool allocation/
lifetime/concurrency, common all-route dispatch, engine/server entities/static
props/filters, actual spawn and editor integration remain separate gates. No
original instructions/tables, assets or private evidence are bundled. All543
editor dependencies and the existing experimental x64 package remain unchanged;
this is component research, not a verified editor collision or visual improvement.


## Prepared public world-trace dispatch checked (2026-11-28)

A new thin prepared dispatcher routes stationary, swept point, and swept hull traces to the existing verified helpers. Four new probes route all owned public calls through that dispatcher. All four accepted native corpora match their immutable complete-record hashes on fresh x86 and x64 builds, repeated twice, with zero warnings. A separate empty-table check confirms all four flag combinations and both compute-position settings preserve the default result when the world is unavailable. Evidence, exact executable identities, and the unchanged 543 editor dependency result remain local under D:/SFM64-development-tests/20261128-prepared-world-trace-dispatch/. This is prepared geometry dispatch only; production resource lifetime, full world loading, entities/static props/filtering, real spawn, editor integration, and full SFM compatibility remain unverified. No editor rebuild was needed.

## Server simple trace-filter orchestration checked (2026-11-28)

An owned server filter now preserves the original decision and service-call ordering. Fresh warning-free x86/x64 builds each repeated twice match6144complete decision/event records and independent predictions. The original predicate executes in a sealed private test image; standard rules, ignored-entity relationships and manager/entity/game collision services are explicit fixtures. Their production implementations, full engine hull entity/static-prop composition, actual spawn and editor integration remain separate gates. This does not update the editor package: all543editor dependencies remain unchanged. Original images, disassembly, private receipts and records are excluded from publication.


## Server standard trace rules checked (2026-11-28)

The server standard-rules predicate and original model getter now have a separate intact-native/owned-x64 comparison. Fresh warning-free x86/x64 builds repeated twice match64000complete decision/event records and independent predictions, covering model/solid/movement types, static/missing-base early returns, collision mask gates and two distinct model queries with low-byte return semantics. Virtual classification/entity/model services are explicit fixtures. Their production bodies, ignored-owner relationships, engine entity/static-prop hull composition, actual spawn and editor integration remain unverified. All543editor dependencies and the current package remain unchanged. Private native images, disassembly, records and receipts remain excluded from publication.

Prepared owner resolution passed; not production.


## Prepared engine hull and point policy checked (2026-11-28)

The outer engine TraceRay policy now has an intact-native/owned-x64 comparison over prepared services. Fresh warning-free x86/x64 builds each repeated twice match11300complete result/event frames and full80-byte enumeration-ray records. It covers hull extents and offsets, supplied Ray_t flags, shortened deltas, all four constant filter modes, static-prop filtering/bypass, candidate overflow, merge metadata and final hull start/exit handling. Clipping receives the complete same shortened ray. Native executable sections and original inputs remain unchanged.

World results, annotation, partition enumeration, entity resolution, predicate and clipping are explicit test services. This does not establish real world/entity contacts, production loading/lifetime, actual spawn or editor integration. The next bridge must verify the prepared-world result conversion and actual world annotation before joining geometry to the outer policy. All543editor dependencies and the current package remain unchanged. Original images, disassembly, fixtures and local receipts remain excluded from publication.


## Typed prepared world result bridge checked (2026-11-28)

A typed adapter now converts the existing prepared world trace into the engine's semantic trace result. Fresh warning-free x86/x64 builds repeated twice pass640complete conversion records against independent C++ and Python wire predictions. Every surface kind, including Default, uses an explicit name-identity resolver; packed properties/flags and world surface index are independent. Internal displacement markers are excluded.

This is a data-conversion check, not a640-case native geometry comparison. The separate11300-case engine policy checkpoint executes the intact original outer trace with prepared service results. Actual engine world annotation, benchmark geometry through this adapter, real entity/static-prop clipping and spawn/editor integration remain unverified. All543editor dependencies and current build package remain unchanged. Private inputs/records/receipts remain excluded from publication.


## World geometry result conversion checked through accepted native corpora (2026-11-28)

All339480queries across four accepted public world-trace corpora now pass through the typed physics-result bridge. Eight fresh x86/x64 builds have zero warnings; both architectures repeat twice. Complete public records retain their immutable accepted hashes, and each92-byte semantic sidechannel independently matches the original84-byte public result under explicit name bindings. Terrain names use one shared semantic identity while properties and world surface indices remain separate.

This extends the prior640-case typed conversion check using benchmark-backed and controlled brush/displacement results. It does not establish outer engine TraceRay with actual geometry: its separate11300-case comparison still supplies world trace answers. Actual world annotation, full world/material/cache production binding, real entity/static-prop clipping, spawn and editor integration remain unverified. All543editor dependencies and existing build package remain unchanged. Private native fixtures, permutation data, reference disassembly, assets and receipts remain excluded from publication.


## Outer engine composed with prepared benchmark hull world checked (2026-11-28)

A new separate fixture executes the intact original outer engine trace, actual prepared BSP brush/displacement world geometry and actual server world-annotation function. Fresh warning-free x86/x64 builds repeated twice match9632benchmark swept-hull queries and36finisher checks. Complete92-byte native/owned physics results and projected outer records match independent predictions derived from the immutable earlier public-world corpus. The previous world-trace-answer fixture has been removed for this bounded corpus.

Entity enumeration remains deliberately empty; work/cache/storage, material/name and world-entity bindings remain explicit prepared fixtures. Actual mixed entity/static-prop clipping and filtering, production loading/lifetime, stationary/point outer-real-world routes, benchmark spawn and editor integration remain unverified. All543editor dependencies and existing package remain unchanged. Private native images, tables, assets, reference disassembly and receipts remain excluded from publication.


## Mixed entity-policy composition checked with prepared benchmark world (2026-11-28)

A separate local fixture now executes the intact original outer trace, actual prepared BSP brush/displacement world and actual server world annotation with three controlled mixed candidate profiles. Fresh zero-warning x86/x64 builds repeat each profile twice; all28896distinct queries and108finisher cases match independent expectations. Complete92-byte trace metadata, ordered callbacks and all80shortened-ray bytes agree. Static predicate bypass, dynamic rejection, start-solid world early return and all-solid stopping are covered.

Entity enumeration/resolution/predicate/clip results remain supplied fixtures. This verifies the outer policy combining prepared real-world geometry with controlled entity results; actual entity/static-prop geometry, native partition, server-filter composition, production lifetime, real spawn and editor integration remain unverified. All543editor source dependencies and current build package remain unchanged. Private native images, tables, assets, disassembly, records and receipts remain excluded from publication.


## Collideable clip dispatch policy checked (2026-11-28)

A separate candidate now implements the original complete collideable dispatch policy through explicit services. Fresh zero-warning x86/x64 builds repeated twice match61440independent cases, including all92trace bytes and ordered callback/full80-byte ray frames. Contents rejection, changing flags, opaque root selection, custom-return handling, six leaf routes, studio metadata and annotation are covered. The native complete dispatcher and initializer execute unchanged; geometry leaf results and metadata providers are supplied test services.

This verifies orchestration, not actual entity geometry or transform evaluation. The next gate is independently verified nonpoint physics collision before joining actual leaf geometry to dispatch. Custom/brush/OBB/hitbox/bounds geometry, server filter composition, production resources, benchmark spawn and editor integration remain pending. All543editor dependencies and the existing package remain unchanged. Original images, assets, local fixtures/disassembly and receipts remain excluded from publication.


## Point/nonpoint physics preparation checked in actual TraceBox (2026-11-28)

An additive candidate now prepares axis-aligned moving boxes and points using the supplied native isRay flag. Fresh zero-warning x86/x64/MASM builds repeated twice match5344cases across all196preparation bytes. Independent checks cover raw radius, support axes and offset/flag invariance;121accepted point preparation/trace baselines remain unchanged. A hardware observer captures preparation inside full native TraceBox, then lets actual collision complete; complete native outputs are identical with observation enabled or disabled. No software patches are used.

The owned program computes preparation only. Original full native collision results do not establish owned hull intersections. Actual owned nonpoint support/search/tree/finalization is the next gate, followed by dispatch geometry, production bindings, spawn and editor integration. All543editor dependencies and the existing package remain unchanged. Original DLLs/assets, private fixtures, disassembly and local receipts remain excluded from publication.


## Complete owned point/nonpoint PHY collision checked (2026-11-28)

A separate owned component now composes actual supported PHY geometry, box/support preparation, compact traversal, convex search, leaf hits and complete trace finalization. Fresh zero-warning x86/x64 builds repeat twice across61pinned supported models:75152distinct point/nonpoint queries match all92semantic result bytes against actual unchanged native TraceBox. The native route uses no observers, patches or supplied collision answers. All7381prior point baselines and7320independent filtered/outside miss expectations remain exact.

The verified scope is fresh scratch, default per-convex contents1, available loose one-solid formats and axis-aligned box queries with original pose angles. Model/bone contents callbacks, persistent cache changes, other/missing/archive formats, actual transformed boxes, engine dispatch leaf composition and production entity/cache/registry ownership remain separate gates. Actual benchmark spawn and editor integration remain unverified. All543editor dependencies and the existing package remain unchanged; original binaries/assets and local evidence stay excluded from publication.


## Per-convex contents checked with actual hull geometry (2026-11-28)

The existing generic contents callback now passes actual native/owned hull collision comparisons across61supported loose PHY models plus two disposable metadata-only variants. Fresh zero-warning x86/x64 builds repeated twice match113524complete92-byte results and156874ordered natural callback records. All75152default baseline records stay unchanged; constant/filtered cases and unsigned callback results have independent predictions. Mask-zero callback records verify that contents is requested before filtering.

The native full geometry executes directly without observers, patches or supplied leaf answers. Contents providers are explicit test services; actual studio/MDL provider and engine clip composition remain the next gate. Fresh scratch only; persistent cache, transforms, multisolid/archive/missing assets, production ownership and real spawn/editor integration remain separate. All543editor dependencies and current build package are unchanged. Original libraries/assets and local controlled inputs/evidence remain excluded from publication.


## Actual studio hull clip composition checked (2026-11-28)

The owned studio clip now combines the verified collideable dispatch, actual PHY hull geometry and parsed MDL model/bone contents. Fresh warning-free x86/x64 builds each repeated twice pass103771queries across61supported models and2controlled copies, preserving25079point baseline results. Complete92-byte collision metadata, dispatch events and99792contents callbacks match. The intact native engine and real VPhysics geometry execute; model/cache/pose/root/world-list providers remain explicit fixtures. The API distinguishes known cache absence from unresolved assets and guards unsupported custom/hitbox/transform inputs.

All543editor dependencies remain unchanged; this produces no new editor build. Scope remains studio solid6 static props, fresh scratch, supported loose one-solid assets and caller-established identity root. Production cache/material/registry/spatial bindings, real entities, benchmark spawn and editor acceptance remain pending. Native code/assets/copies/observations and local test receipts are excluded from publication.


## Real studio hull geometry in outer world traces verified (2026-11-28)

A separate fixture now runs the intact original outer engine trace, prepared
benchmark BSP brush/displacement geometry, original studio clip and real
VPhysics contacts. Fresh warning-free PE32/PE32+ builds, each repeated twice,
match77056queries across two supported loose models and four controlled
profiles. Complete92-byte traces, outer callback order and full80-byte
shortened/input ray checks pass. Each prop clip is independently replayed
through the accepted native studio test;7866non-solid ties keep the first prop.

Prop placements and enumeration order are explicit controlled fixtures, not
actual BSP prop population or native hull spatial ordering. Model/cache/pose,
material/world and work-storage services remain supplied. Server and client
annotation world identities are explicitly bound; their general equivalence
is not assumed. Only available loose one-solid studio solid6 props, fresh
scratch, modes0/3 and null query transforms are admitted. Dynamic entities,
production resource ownership, benchmark spawn and editor integration remain
unverified. All543editor dependencies and the existing experimental build are
unchanged. Prior receipts are preservation guards, not freshly rerun tests.
Original images/assets/tables and local evidence remain excluded from publication.


## Fixed-insertion native hull partition ordering verified (2026-11-28)

A separate additive hull partition now matches the actual original stationary
box and swept-hull candidate order. Fresh zero-warning PE32/PE32+ builds, each
repeated twice, pass10876queries and14386callbacks, including4766player hulls,
explicit swept zero-delta flags, grid/world boundaries, wide identities, masks,
coarse options, duplicate suppression and exact early-stop prefixes.1598queries
differ from insertion order. Independent membership checks supplement the native
ordered-list comparison. No original code/data arrays are embedded.

Inputs are prepared registered benchmark boxes or controlled boxes. Native
allocator/locks and complete partition routines execute with explicit cache-scope
and profiling services. Fixed insertion only; mutations/concurrency, actual BSP
loading/population, full world+prop geometry through this partition, spawn and
editor integration remain unverified. Existing point components and all543editor
dependencies are unchanged; the experimental editor package is unchanged.
Private images/assets/disassembly/receipts remain excluded from publication.


## Available hull asset ownership checked (2026-11-28)

An available-only immutable MDL/PHY hull asset owner now retains checked studio contents, a shared one-solid hull shape and its source path. The derived owned x64 probe matched 103,771 saved queries twice against the accepted original-engine traces, dispatch records and contents callbacks. Caller-lifetime and rejection checks passed. This is compatibility research, not map asset discovery or editor integration: real BSP static-prop population, cache policy and partition registration remain unverified. The current editor build is unchanged. Private inputs and receipts stay local.


## Retained hull registration bounds checked (2026-11-28)

Hull shapes now expose bounds through the existing checked geometry helper. Fresh original x86 and owned x64 programs, each repeated twice, match 20,786 poses across 61 supported models, including 778 registration poses. Bounds safety checks pass; a rebuilt owned x64 studio probe also matches all 103,771 saved native traces, events and contents streams twice. The original trace executable was not rerun for that replay.

This removes a hull registration prerequisite. Actual BSP population, unavailable collision state, registration and full partition/world/prop composition remain separate gates. The editor package is unchanged. Original binaries, assets and private evidence stay local.


## Prepared BSP hull population checked (2026-11-28)

An immutable hull snapshot now reads actual benchmark prop poses/model ordinals and retains explicitly supplied available hull assets. It computes physical registration bounds and delegates ordered queries to the verified hull partition. Fresh original registration (3,859cases, twice) and partition comparisons match the485-prop/145registered benchmark. All2,648hull queries, repeated twice for both missing/empty cache fixtures, match full ordered lists and stored bounds/masks. Ownership/identity rejection checks pass, and unsupported solid2 rejects before query output. All three builds have zero warnings.

Cache states remain explicit completed host fixtures; the helper does not equate loose-file absence with native cache absence or implement general archive lookup. Original registration and full partition run in separate reference processes. Combined world/prop collision, material binding, dynamics, spawn and editor integration remain unverified. The current editor package is unchanged; private original inputs/records stay local.


## Registered prop hull contact binding checked (2026-11-28)

Registry-backed hull clipping now retains the registered asset and uses each actual BSP prop pose/reference handle. Fresh original x86 and owned x64 programs, each repeated twice, match26,100queries over145registered props/38models: complete92-byte traces, dispatch/hit records and contents callback streams. Cases include stationary and player hulls, explicit swept zero-delta and far misses.142props produce contacts in this corpus; no exhaustive coverage is claimed. Both builds have zero warnings, and invalid/disabled identity requests reject before callbacks.

Cache/model/surface/world services remain explicit fixture inputs. This gate verifies individual prop contacts; it does not perform broadphase/world/outer merging, production lookup, spawn or editor acceptance. The current editor package remains unchanged, and original binaries/assets/private records stay excluded from publication.


## Prepared world and registered prop hull tracing checked (2026-11-28)

A new derived fixture connects actual benchmark prop poses/retained hull assets to the original spatial partition and prepared brush/displacement world traces. Fresh native x86 and owned x64 programs, each repeated twice, match19,264profile/case combinations in modes0/3: complete92-byte final traces, shortened rays, ordered resolution/filter/clip events, per-prop contacts and registration records. Props win552cases and the world wins9,180. Both builds have zero warnings. The original generic partition pool-release executes normally; the declared world work-pool/cache/material services remain supplied.

This verifies prepared collision composition. Native whole-engine startup, general resource/cache discovery, production material IDs, dynamics/server filters, measured spawn and editor acceptance remain incomplete. Wiring currently resides in research fixtures and needs a bounded reusable x64 adapter extraction. The current editor package is unchanged. Original binaries/assets, private permutation data and records remain excluded from publication.


### Registered static-hull trace adapter (2026-11-28)

Added a synchronous x64 adapter that composes the existing prepared-world trace, registered static-prop hull scene, and hull clip service while preserving candidate order, mode policy, and the outer 1024-item cap. The derived isolated x64 replay matched five pinned earlier native-x86 streams in two profiles and two repeats with zero compiler warnings. This remains a controlled fixture gate; production surface resolution, live asset discovery, dynamic entities, and editor integration are incomplete. No original game files or benchmark assets are included in the publication snapshot.


### Configured material surface names in hull traces (2026-11-28)

A new isolated comparison connects the existing configured loose-file material resolver to registered static-hull tracing. Owned resolution of 79 model/bone surface records matches pinned original parser evidence. Fresh original x86 world/partition/studio/physics execution and owned x64 geometry agree on five output streams for 19,264 profile/query combinations, twice per architecture, with zero build warnings. Original x86 clipping receives explicitly supplied parser-derived prop surface IDs. Cache completion, prepared-world services and world identity remain test inputs; live resource discovery and benchmark spawn/editor acceptance remain incomplete. The editor package is unchanged. Private reference binaries, data and receipts remain excluded from publication.


### Measured benchmark spawn contacts (2026-11-28)

New isolated probes evaluate all four actual map spawn origins with the installed standing hull and500-unit downward trace. Fresh original x86 collision routines and owned x64 geometry match in both face modes and repeated runs, with zero warnings. All eight mode/origin cases hit the world without starting solid. This gate verifies contacts only: actual spawn selection, server filter wrapper, placement/setter composition, dynamic entities and editor behavior remain incomplete. No editor build changed; private game data and native evidence remain excluded from publication.


### Placement composed with live collision queries (2026-11-28)

New isolated tests execute original placement and server trace-wrapper routines, forwarding their live requests to original collision geometry in a child test process. Independent owned placement and collision execute x64. Four supplied benchmark spawn origins in both face modes match on full traces, requested positions and setter/reset order, twice per architecture; all four programs build with zero warnings. Native ray padding is preserved in execution and normalized only in semantic comparison. This remains static geometry with supplied spawn/cache/world services and observed setters; live team selection, dynamic actors, full world-material resolution and editor acceptance remain incomplete. No editor package changed; private original data and reference artifacts stay excluded.


### Effective world material table in combined hull traces (2026-11-28)

New isolated tests compose the checked BSP collision surface table with registered hull traces. Eight supplied effective-material scenarios match native collision geometry and owned x64 results in both trace profiles and repeated runs, with zero warnings. Full geometry remains unchanged while intended surface properties vary; unknown names and secondary displacement properties are exercised on actual contacts. Original geometry uses pinned earlier original surface-policy output; owned tables are independently built from supplied parameter inputs. Automatic material-file/shader resolution remains incomplete. No editor package changed; private inputs and original reference artifacts remain excluded.


### World material files and initialized collision fields (2026-11-28)

The actual87world materials, including a packed patch, now pass original-versus-owned file/patch loading, complete parameter initialization and collision string-field comparisons. Three additional controls cover primary/secondary fields, authored empty leaves and patch behavior. Both declared HDR/LDR profiles pass twice with zero build warnings. A new adapter snapshots string-valued collision fields from initialized material state; failed/error materials and generic non-string fields remain outside its scope. Full world-trace integration with these file-derived outputs is the next step. Explicit mount/profile services remain bounded inputs; no full material lifecycle, live startup or editor completion claim. Private reference data remain excluded; editor package unchanged.

### Real world material trace wiring (2026-11-28)

The actual 87 benchmark world-material files and initialized collision strings now feed the combined original-versus-owned static hull trace gate. The original x86 surface-policy probe receives fields from the original material pipeline, while owned x64 table construction receives the separate owned pipeline output. Fresh x86/x64 trace builds pass in native modes 0 and 3, across both material profiles and two repeats per architecture; complete trace/event/ray/leaf/registration streams match. Material contact IDs and hit counts were extracted from the verified outputs. This remains a bounded test adapter using explicit native services and accepted RX fragments; full engine startup, dynamic content, editor integration and complete SFM compatibility remain unverified. No editor build was needed and no proprietary test data is included here.
### File-derived surface properties in measured spawn placement (2026-11-28)

Fresh original x86 and owned x64 placement/collision test programs agree across four supplied spawn origins, both material profiles and face modes, each repeated twice. All four builds have zero warnings. The64live requests compute collision geometry, matching placement and setter behavior while using independently supplied original/owned file-derived material inputs. Contact property IDs are0and9. Material generation is authenticated earlier evidence, not rerun here. Selection/team eligibility, dynamic actors, live setters/startup and editor acceptance remain unverified; the test process boundary is not editor architecture. The editor package is unchanged and private data remains excluded.
### Team spawn traversal (2026-11-28)

An owned x64 traversal helper matches the complete original x86 chooser on17,185stable-list cases, each architecture repeated twice with zero build warnings. Comparisons include selected IDs, success and lookup/predicate/dirty-origin event order across normal and relaxed passes, cached hints and zero origins. Entity lookup, eligibility and dirty transform services remain explicit fixtures. Actual team eligibility, occupancy, live startup/list/cache behavior and editor integration are pending; this does not establish the benchmark's selected entity. The editor package is unchanged; proprietary reference evidence remains private.
### Team spawn eligibility policy (2026-11-28)

New owned x64 eligibility policy matches the complete original game-rule routine across21,504controlled cases, each architecture repeated twice, with zero warnings. The actual team-spawn class predicate is identified through installed RTTI/vtable evidence and executes in the native comparison. Team/disabled branches, bounds and dirty-origin services, strict occupancy requests and relaxed trace requests/results match. Occupancy, type resolution and initialized runtime state remain declared test services. Actual chooser composition, live entity/team/cache state, dynamic occupants and editor acceptance remain incomplete. The editor package is unchanged; original binaries and private reference evidence remain excluded.
### Spawn occupancy and composed selection policies (2026-11-28)

The strict occupancy adapter now matches the complete original routine on14,784cases, including exact floating-point request bits and the actual player collision mask. A second test executes original chooser, eligibility and occupancy routines together against independently composed x64 helpers:80,128cases agree on selection, event order, requests and dirty state. Each architecture repeats twice; all four fresh builds have zero warnings. Final collision results and entity/startup services remain supplied fixtures, so actual geometry composition, live map selection, dynamic occupants and editor acceptance are still pending. The editor package is unchanged; private evidence remains excluded.
### Stationary geometry selection integration — incomplete (2026-11-28)

The experimental selection bridge now carries exact stationary trace requests into original and owned geometry tests. Fresh parent/child builds have zero warnings and one start-solid query matches completely. A later clear/miss query crashes in the original x86 reference child while the owned x64 query completes; the full integration test fails. New stationary adapters and test fixtures remain unverified and are not connected to the editor. Existing verified policy tests and editor package remain unchanged. Diagnosis is handed to Sol Very High; private crash inputs/logs/reference binaries remain excluded.
### Stationary selection reference crash diagnosis — integration incomplete (2026-11-28)

A private diagnostic traced the original-reference crash to missing nested visit-buffer services in the new test fixture. The corrected fixture now reaches a complete comparison, but a clear/miss result differs in plane and surface metadata between original and owned code. The full integration test still fails; new stationary adapters remain experimental and outside editor use. Fresh builds have zero warnings. Existing verified policy tests, swept tracing and editor package remain unchanged. Sol Max is the next debugging step; proprietary diagnostic data remains excluded.
### Stationary miss discrepancy resolved; contact comparisons pass (2026-11-28)

The apparent stationary miss-metadata difference came from omitted native fixture bounds, normals and leaf contents. Supplying the established stationary inputs makes original and owned traces agree without changing geometry or metadata-reset algorithms. Fresh live selection tests pass112collision requests, including strict/relaxed paths and all child streams. A separate1,014-box stationary contact corpus passes all16runs across both architectures, material/face profiles and modes0/3 with zero warnings. Distinct coverage includes2,012prop winners across129props, world hits, misses and controlled predicate accepts/rejects. Old native data selects test locations only; combined expectations are freshly executed original results.

These are bounded static-scene comparisons. Actual runtime entity-list/cache/team initialization, dynamic actors and editor acceptance remain incomplete. The editor package and543dependencies are unchanged, and original SFM files were read-only. Private game data, reference binaries, logs and receipts remain excluded. Sol High is sufficient for the next entity-lookup investigation; Sol Max is no longer needed for the resolved discrepancy.
### Server classname lookup milestone (2026-11-28)

An owned lookup policy now matches complete original server lookup and classname matching on47,142stable-list cases, each architecture repeated twice with zero compiler warnings. Inputs include93actual map classnames and controlled list orders, missing slots, previous handles and pointer-identity cases. Selected IDs and full node/handle/warning/ASCII folding events agree. Actual runtime list creation/order, cache/lifetime/team state, full chooser wiring and editor acceptance remain pending. The editor package is unchanged; original reference/game data stays private.
### Actual classname lookup and spawn chooser together (2026-11-28)

The original classname lookup, matcher and spawn chooser now execute together against independently composed owned x64 helpers, replacing the earlier supplied selected-ID lookup callback in this test. All42,336stable-list cases match complete result/event/dirty-state streams, twice per architecture; fresh x86/x64 builds have zero compiler warnings. Inputs include93actual map classname/origin records plus controlled alternatives and declared list orders/handles. Missing-slot warning callbacks are expected test events, not compiler warnings.

Eligibility answers, ASCII folding, dirty recomputation and stable entity state remain explicit services. Actual runtime creation/order/team/cache/lifetime, full eligibility/geometry composition and editor acceptance are still incomplete. The editor package and543dependencies are unchanged. Original reference/game data, test inputs, binaries and private logs/receipts remain excluded. Sol High remains appropriate for the next bounded composition gate.


### Lookup, chooser, eligibility and occupancy together (2026-11-28)

The intact original lookup, matcher, chooser, eligibility and occupancy routines now execute together against independently composed owned x64 policies. All 16,128 clean-state cases match full results and service/request events, twice per architecture. Both fresh builds have zero warnings. The corpus covers declared map/classname lists, previous handles, teams, disabled/type states, zero origins, and both clear/blocked results for normal and relaxed collision requests.

Final collision results, type resolution, bounds, ASCII folding and initialized stable entity state remain explicit test services. Real geometry with this lookup provider, runtime creation/team/cache/lifetime, dynamic actors and editor acceptance remain incomplete. The editor package and its 543 dependencies are unchanged. Private original/game data, inputs, reference binaries, logs and receipts remain excluded. Sol High remains appropriate for the next bounded geometry integration.


### Actual lookup with freshly computed static collision (2026-11-28)

The original classname lookup and spawn-selection policies now run together with freshly computed original/owned world and registered-prop collision results. Eight repeated runs across both architectures and material profiles pass 160 live collision requests, including clear, blocked, normal and relaxed paths. All final selection/event/state output and all five child-data streams agree. Four fresh builds have zero warnings; the editor package and its 543 dependencies are unchanged.

This remains a clean-state static-scene comparison with explicit list/team/type/bounds services. Runtime creation/order, initialized team/cache/handle lifetime, dynamic actors and editor acceptance are incomplete. The synchronous child boundary is test-only. The verifier additionally authenticates the model manifest against pinned asset-scope records. Original game/reference data, private inputs, binaries, logs and receipts remain excluded. Sol High remains appropriate for the outer selector/cache boundary.


### Outer spawn selector and cache composition (2026-11-28)

The original outer selector now runs with actual lookup, chooser, eligibility and occupancy policies against independently composed x64 helpers. All 1,512 controlled cases match twice per architecture, including valid/stale/null/invalid cached handles, full serial checks, failed selections retaining a candidate, typed-state updates and world fallback. Two fresh builds have zero warnings.

A second comparison includes freshly computed original/owned world and registered-prop collision: eight runs across architectures and material profiles pass 112 current collision requests. Final selection, cache, typed state, all events and all five child-data streams agree. All four fresh parent/child builds have zero warnings. The editor package and its 543 dependencies remain unchanged.

Stable initialized state, type resolution, bounds, character folding and world interfaces remain explicit services. Runtime startup/team/list/cache ownership and lifetime, dynamic actors and editor acceptance are incomplete; the next task investigates those inputs rather than guessing them. The child boundary remains test-only. Original/game/reference data, private inputs, binaries, logs and receipts remain excluded. Continue Sol High for startup-state recovery.


### Spawn startup provenance — partial (2026-11-28)

The actual server cache initializer is now verified against an owned x64 helper: it establishes four invalid recent-spawn handles. Both architectures pass16initial patterns twice with zero warnings, preserving surrounding memory. Its registration in the installed CRT initialization sequence is statically authenticated; full original startup is not executed.

The map's authored TeamNum targets an initial-team field, while selection reads a separate active-team field. Authored zero therefore does not establish the player's runtime team. Disabled-field mapping and factory writes are identified, but actual base construction, keyvalue application, team mutation, entity/handle/string lifetime and player/world initialization remain incomplete. These must be established before editor integration. The editor package and543dependencies are unchanged; private original/reference data, binaries, logs and receipts remain excluded. Continue Sol High for native construction and field-transfer recovery.


### Initial-to-active team transfer (2026-11-28)

Actual original base Spawn and team mutation now match independently composed x64 policies on1,680controlled cases, twice per architecture. Both fresh builds have zero warnings. Complete entity/edict/notification state and event output agree, including unchanged-team behavior, notification ordering and preservation of active team when initial team is zero.

This comparison supplies only the notification accessor and excludes other Spawn model/targetname services. It does not execute construction or keyvalue parsing. The actual player has a different team-change override, so base/CTFTeamSpawn results are not claimed as player behavior. Native string dispatch and complete startup provenance remain the next work. The editor package and543dependencies are unchanged; private original data, binaries, logs and receipts remain excluded. Continue Sol High.


### Team-spawn startup key parsing (2026-11-28)

Actual original derived/base string handlers, field parser, decimal conversion and base team-transfer path now match owned x64 policies on2,028cases, twice per architecture. Both fresh strict builds have zero warnings; complete entity, key-buffer, notification and error state agree. Actual target field descriptions are generated by original metadata initializers. The checks cover malformed text, decimal saturation, case variations, key suffix removal and the authored zero/zero field pair.

This is a bounded TeamNum/StartDisabled comparison, with explicit static C locale/debug-filter configuration and external registration/storage/notification services. Other valid keys, full construction, allocation/list/handle/string lifetime, player-specific behavior and editor integration remain incomplete. The editor package and543dependencies are unchanged. Private original/reference data, inputs, disassembly, binaries, logs and receipts remain excluded. Continue Sol High for allocation and constructor-service provenance.

### Entity memory and network-component initialization (2026-11-28)

Actual original entity allocation now demonstrably clears deliberately nonzero storage, using both original clearing paths. The original network-component constructor also matches owned x64 initialization, alone and after allocation. Both fresh strict builds pass1,792cases twice per architecture, with zero warnings and full surrounding-memory preservation. Allocation sizes include the reference factory size; owned state preserves native-width identities.

Only successful storage requests and bounded network-component initialization are covered. Underlying storage/release are supplied owner services; complete entity construction, real owner/list/handle/string lifetime, player/world startup and editor integration remain incomplete. The editor package and543dependencies are unchanged. Private original/reference data, inputs, disassembly, binaries, logs and receipts remain excluded. Continue Sol High for the remaining constructor services.

### Complete fresh-zero base entity construction (2026-11-28)

The complete original base constructor now executes without replacing its callees and matches independently reconstructed x64 logical defaults. Both fresh strict builds pass640cases twice per architecture, with zero warnings and complete object, guard and construction-event agreement. Storage, declared clock and shared-origin inputs remain explicit; original constructor field writes execute directly.

This establishes controlled fresh-zero/no-edict construction, with native-width owned bindings and a separate reference-format comparison adapter. It does not implement original C++ ABI objects, owning runtime entities or later player/world initialization. Full derived factory, classname interning and edict/list/handle/string lifetime remain incomplete. The editor package and543dependencies are unchanged. Private original/reference data, inputs, disassembly, binaries, logs and receipts remain excluded. Continue Sol High for derived creation and attachment.

### Network owner and engine-record attachment (2026-11-28)

Actual original network attachment and owner lookup now match owned x64 state, both independently and after complete controlled base construction. Both fresh strict builds pass324cases twice per architecture, with zero warnings. Full entity/record/neighbor state and storage-request events agree, including flag replacement and preservation of serial/networkable data. Owned pointer fields retain native64 width.

Engine record storage remains a supplied retained-memory service; real allocation/retirement, serial generation and owner-list registration are incomplete. Complete classname handling additionally requires verified string-pool ownership and registration/list notifications before full derived factory or editor integration. The editor package and543dependencies are unchanged. Private original/reference data, inputs, disassembly, binaries, logs and receipts remain excluded. Continue Sol High for classname-pool lifetime.

### Classname string ownership and cleanup (2026-11-28)

Actual original classname-pool initialization, string copying, interning, lookup, growth, clear and pool destruction now match independently owned native64 strings. Both fresh strict builds pass1,302lookups across two lifetimes twice per architecture, zero warnings. First spelling and equal-name pointer identity survive caller-buffer mutation and12forced-moving original node reallocations; all685owned strings per run and original node storage are released with guards intact.

The owned pool preserves the wrapper's ASCII-insensitive identity and stable-copy lifetime, using native pointers and a separate container. Original tree ABI/capacity/failure behavior and full game-system shutdown are not claimed. Entity-owner/list/serial initialization, full derived factory/registration and editor integration remain incomplete. The editor package and543dependencies are unchanged. Private original/reference data, inputs, disassembly, binaries, logs and receipts remain excluded. Continue Sol High for initialized entity ownership.

### Entity-owner slot and serial initialization (2026-11-28)

The original base/global entity-list constructors now match independently owned native64 initialization. Both fresh strict builds pass20whole-owner configurations twice, zero warnings, checking all8,192slots and163,840declared random-service requests per run. Serial assignment, reciprocal free-list links, exact membership, headers, tail fields and padding agree; surrounding private image data is preserved.

Random streams are controlled test inputs, not a claim to reproduce the live engine seed or runtime serial sequence. The owned logical layout uses native-width entity identities and separate indexed links. Actual registration/retirement, handle updates, listener ownership, full derived factory and editor integration remain incomplete. The editor package and543dependencies are unchanged. Private original/reference data, inputs, disassembly, binaries, logs and receipts remain excluded. Continue Sol High for registration and lifecycle verification.

### Reserved entity registration and handle assignment (2026-11-28)

Actual original registration now matches independently owned native64 state on freshly initialized owners and fully constructed controlled base entities. Both fresh strict builds pass96sequences of five registrations twice per architecture, zero warnings. Whole slot/entity/record state and1,680intermediate callback observations agree, including active-list order, serial overrides, packed handles and owner counts. Native pointer width is preserved independently of the comparison format.

This is a bounded compatibility probe, not editor integration. It covers fresh reserved slots and empty listeners; general allocation/removal, stale handles, listener ownership, full derived factory and real world/player startup remain incomplete. Original engine record serial and entity handle are explicitly separate. The editor package and543dependencies are unchanged. Private original/reference data, inputs, disassembly, binaries, logs and receipts remain excluded. Continue Sol High for entity retirement and lifecycle verification.


### Entity removal, serial retirement and reuse (2026-11-28)

Actual original removal, free-slot allocation and handle resolution now match independently owned native64 lifecycle state. Fresh strict x86/x64 builds each pass36sequences twice, zero warnings:360occupied removals,360empty no-ops,360registrations,1,602intermediate observations and12,096handle lookups per run. Full slot/entity/record state agrees, including serial wraparound and rejection of old handles after the same entity and slot are reused.

This verifies logical registration/removal with retained test storage, not original destruction or engine-record retirement. Free-list exhaustion, listeners, full factory/classname notifications and editor integration remain incomplete. The editor package and543dependencies are unchanged; private original/reference inputs, disassembly, binaries, logs and receipts remain excluded. Continue Sol High for complete classname and factory composition.


### Complete fresh team-spawn entity creation (2026-11-28)

The complete original team-spawn factory now matches independently owned native64 creation state, composing the verified constructor, classname pool, record attachment, owner registration and fresh notification path. Fresh strict x86/x64 builds pass48scenarios with240creations twice per architecture, zero warnings. Full entity/owner/record state, retained classname text and960intermediate observations agree. Tests cover null/empty/case-equivalent names, supplied/new records and boundary indices.

This verifies fresh controlled creation, not complete gameplay startup or editor integration. Active notification scheduling, real engine-record producer/retirement and post-creation keyvalue/Spawn composition remain incomplete. The editor package and543dependencies are unchanged. Private original/reference inputs, disassembly, binaries, logs and receipts stay excluded. Continue Sol High for fully constructed spawn initialization and team behavior.


### Constructed team transfer with real engine accessor (2026-11-28)

Actual complete spawn factories now feed verified team changes through the real server-to-engine accessor path in the private reference test. Fresh strict x86/x64 builds each pass600team calls twice, zero warnings. All owner/entity/record/accessor state and1,260call observations agree, including unchanged-team no-ops and preservation of neighboring records. The owned native64 test remains independent of original DLL inputs.

This verifies team transfer, not complete derived Spawn or gameplay startup. Engine storage is retained test input; allocation/retirement and the derived world-hull trace remain incomplete. The editor package and543dependencies are unchanged. Private original/reference artifacts stay excluded. Next is bounded TeamNum/StartDisabled integration under Luna Medium, then Sol High for full Spawn geometry.


### Stationary world trace and prop-contact verification (2026-11-28)

The current native reference probe now matches the independent 64-bit implementation for the formerly failing stationary clear-trace metadata case. A fresh stationary selection matrix passes for both supported material profiles and x86/x64 builds. A separate 8,112-query stationary world/static-prop batch verifies miss, world-hit, prop-hit, and filter cases across repeated native and 64-bit runs.

These results cover the declared static geometry fixtures. They do not establish dynamic actor filtering, live game startup state, or full editor compatibility. Original installation files and private test artifacts remain excluded from publication.

### Spawn classname lookup in chooser tests

The spawn-selection compatibility tests now execute the original entity lookup and chooser together in the x86 reference run and compare them with the owned 64-bit lookup/traversal implementation. The deterministic controlled fixture suite passes 42,336 cases per run, with matching results across repeated x86 and x64 executions. It covers lookup order, prior handles, classname matching, and chooser traversal while keeping test services for selected eligibility and dirty transforms explicit. Runtime entity creation order, full game startup state, dynamic actors, and editor integration remain unverified; this is a bounded compatibility result, not a complete SFM port.

### Static spawn-startup provenance review

A read-only review of the benchmark map and server startup code verified the authored team-spawn fields and the native server's initial invalid-handle values for its four spawn-cache slots. This is static evidence only: it does not establish live player/team selection, world/game-rules initialization, or full map-load behavior. Those lifecycle integrations remain incomplete. Private reverse-engineering artifacts and original game files are not included.


### Constructed spawn keyvalue compatibility

The reference tests now apply startup keyvalues to completely factory-created, registered spawn entities and compare them with the owned x64 adapter. Fresh x86 and x64 builds pass 1,800 sequential keyvalue operations per run in two runs each, with zero compiler warnings. Full entity, identity, list, classname, record, notification and accessor state checks confirm that only the intended startup fields change. The tests cover numeric limits, overflow, text values, repeated assignments, key casing and suffixes.

This verifies a bounded factory/parser composition. Derived spawn geometry, normal game startup and editor integration remain incomplete. Private reference artifacts and original game files remain excluded from publication.


### Derived spawn dependency audit

A static audit now identifies the derived spawn method's rules, bounds, trace interface and collision-filter dependencies. It also documents how its trace request differs from the earlier placement fixture. Complete rules/world lifetimes, origin setup and full spawn execution integration remain unverified. This audit changed no editor behavior or build package; private original-code evidence remains excluded.


### Rules object lifecycle provenance

The static audit now identifies the real rules factory, constructor chain and destructor/release path. It also establishes that the rules pointer is published before derived construction finishes, so pointer presence alone cannot prove readiness. Game-system membership, transitive initialization services and runtime lifetime integration remain unverified. Editor behavior and build packages are unchanged.


### Executed game-system ownership comparison

A new isolated native-reference versus owned x64 test verifies construction, deferred startup, registration and retirement for the per-frame game-system base used by rules objects. Both system collections and all three-object removal orders match independent expected results across repeated runs. Fresh builds have zero warnings. Collection growth and complete rules/world/editor integration remain incomplete; editor packages are unchanged.


### Growing game-system collections

The isolated game-system comparison now covers real collection growth beyond the initial capacity. Both x86 reference and owned x64 builds match independent expectations for 5, 9 and 17 objects through startup and retirement, including all stored entries and allocation guards. Seventy-two process runs passed with zero build warnings. Allocation failure and complete rules/world/editor integration remain outside this verified domain; editor build packages are unchanged.


### Listener initialization provenance

A static audit identifies the rules constructor's event-listener service and its registration/removal paths. All five event definitions exist in the installed resource, but runtime definition loading and successful subscriptions remain unverified. The constructor's listener flag alone does not establish subscription success. Manager and schema lifetimes are the next integration dependencies. Editor behavior and packages are unchanged.


### Empty event-manager initialization and cleanup

An isolated reference-versus-owned x64 test now verifies complete empty event-manager construction, repeated reset and cleanup. Fresh x86 and x64 builds each passed two runs with zero warnings, matching independent full-state expectations and allocation guards. This is a bounded compatibility test, not an editor feature: event definition loading, subscriptions, dispatch and complete rules/world integration remain unverified. Editor behavior and build packages are unchanged; private reference artifacts and original game files remain excluded from publication.


### Event-definition loader ownership audit

A static audit identifies the event loader's file handling, temporary parsed trees, persistent descriptor ownership and cleanup dependencies. It also confirms that an existing KeyValues provider can be reused for the matching constructor. Runtime definition loading, subscriptions and complete rules/world integration remain unverified. This work changes no editor behavior or build package; original files and private reference artifacts remain excluded from publication.


### Executed engine KeyValues node lifetime

The isolated reference-versus-owned x64 tests now cover actual engine KeyValues construction, genuine symbol lookup, integer fields, nested keys, duplicate siblings and cleanup. Fresh x86 and x64 builds each passed two runs with zero warnings, matching independent state expectations. Existing owned data and lookup helpers were reused. String payloads, full event-file parsing, subscriptions and complete rules/world integration remain unverified. Editor behavior and build packages are unchanged; private reference providers and artifacts remain excluded from publication.


### KeyValues string ownership and parser prerequisites

New isolated tests verify genuine engine string allocation, replacement and cleanup against the owned x64 data helper, including empty values, longer strings and nested fields. Fresh builds passed twice per architecture with zero warnings. The audit also identifies the C runtime thread initialization needed before the engine's document parser can be tested. Full parser execution, event schemas and subscriptions remain unverified. Editor behavior and build packages are unchanged; original files and private evidence remain excluded from publication.


### Engine C runtime thread lifetime

An isolated test now executes the original engine's C runtime thread initialization, thread-local error storage and cleanup. Fresh x86 and x64 builds each passed twice with zero warnings, including worker-thread isolation and retirement. This closes a prerequisite for testing the engine's event-definition parser; document parsing and event subscriptions remain unverified. Editor behavior and build packages are unchanged, and private reference artifacts remain excluded from publication.


### Engine event-definition buffer parsing

The actual engine buffer parser now matches the existing owned x64 parser on 25 checked documents, including the installed event-definition resource. Fresh builds each passed twice with zero warnings. Tests cover nested data, duplicate keys, numeric types, long tokens and error state carried between documents, with source and allocation guards. This verifies raw parsing within the tested grammar. Persistent event schemas, filesystem loading, subscriptions and full rules/world integration remain incomplete. Editor behavior and build packages are unchanged; original resources and private evidence remain excluded from publication.


### Persistent event-schema ownership

New isolated tests verify that parsed string-valued event definitions become independently owned persistent schemas and survive deletion of their temporary input. Fresh x86 and owned x64 builds each passed twice with zero warnings, covering 512 definitions, duplicate replacement, flags, field types, growth and cleanup. The installed event-definition resource is included in the read-only comparison. Numeric value-to-string conversion remains explicitly unsupported in this bounded candidate until verified; filesystem loading, subscriptions and full rules/world/editor integration remain incomplete. Editor behavior and build packages are unchanged; original files and private evidence remain excluded from publication.


### Numeric event flags and conversion ownership

The isolated event-definition tests now cover signed integer values as well as strings. They verify the original number-to-text mutation and allocation lifetime, then use that behavior in persistent schema registration, including minimum and maximum integers and numeric flags. Fresh x86 and owned x64 conversion, registration and previous string-only regression builds all passed twice, with zero warnings. Floating-point and wider numeric conversion, filesystem loading, event subscriptions and full rules/world/editor integration remain incomplete. Editor behavior and build packages are unchanged; original files and private evidence remain excluded from publication.


### Event debug configuration lifetime

Isolated tests now verify the original event-debug variables’ constructors and cleanup, including their real parent pointers, copied default strings and numeric caches. Fresh x86 and owned x64 builds each passed twice with zero warnings. This closes a prerequisite for testing listener registration. The verified scope is the pending default configuration; public console registration, enabled logging, listener memberships and full rules/world/editor integration remain incomplete. Editor behavior and build packages are unchanged; original files and private evidence remain excluded from publication.


### Executed listener membership and ownership

New isolated tests execute listener registration and removal with genuinely parsed event definitions and initialized debug controls. Fresh x86 and owned x64 builds each passed twice with zero warnings, covering 63 operations per run: duplicates, multiple events, growth, removal, re-addition, active schema reload and reset. Tests also check allocation counts, inactive slots and unchanged borrowed listener objects. Callback dispatch, real event-file loading, full console registration and complete rules/world/editor integration remain incomplete. Editor behavior and build packages are unchanged; original files and private evidence remain excluded from publication.


### Filesystem-backed event definitions

New isolated tests execute the complete original event-file loader through a real filesystem interface and compare it with the independent x64 implementation. Fresh builds each passed twice with zero warnings: 58 operations per run, including the installed definitions, missing and empty files, changed contents at the same filename, path lookup, numeric flags and the 512-definition limit. Tests check filename tracking, storage growth, temporary-data cleanup and read-only input preservation. The owned implementation reuses the existing parser and schema components. Full console registration, broader file grammar, event dispatch and complete rules/world/editor integration remain incomplete. Editor behavior and build packages are unchanged; original resources and private evidence remain excluded from publication.


### Registered console and event service composition

New isolated tests register the event-debug controls through the original console provider, then load event files and exercise listener membership in the same process. Fresh x86 and independent x64 builds each passed twice with zero warnings. Seventeen lifecycle snapshots cover named lookups, repeated initialization, preserved values, event-file loading, listener add/remove and cleanup in the required order. The implementation reuses the existing startup and event components. This verifies the tested default configuration; broader console behavior, callback dispatch and full rules/world/editor startup remain incomplete. Editor behavior and build packages are unchanged; original resources and private evidence remain excluded from publication.


### Team construction and initialization prerequisite

New isolated tests execute original team construction and name/index initialization, comparing the results with independent x64 code that reuses the existing entity and network helpers. Fresh x86 and x64 builds each passed twice with zero warnings: 320 construction cases and 360 initialization operations per run. Tests cover name padding/truncation, repeated updates, direct and deferred notification inputs, and real server-to-engine change-accessor calls in the reference process. Whole guarded object and record storage matches independent expectations. This is a tested prerequisite, not integrated editor behavior. Full registered team-manager creation, classname indexing, scheduling, entity destruction and complete rules/world/editor startup remain incomplete. The manager's tracking-list cleanup is separate from entity destruction. Editor dependencies and build packages are unchanged; original files and private reference artifacts remain excluded from publication.


### Registered team factory and name ownership

New isolated tests now create real reference team entities through the original registered factory and compare them with the independent x64 implementation. Fresh builds each passed twice with zero warnings: 140 registrations, 283 lookups and 60 team creations per run. Tests cover registry growth, case-insensitive lookup, missing-factory refusal, copied names, record and entity registration, and cleanup. Clearing the registry preserves live entities' separately owned classnames. The implementation reuses existing entity, string-pool and network components. Classname grouping/index creation, scheduling, complete entity destruction and full team-manager/rules/world/editor startup remain incomplete. Editor dependencies and build packages are unchanged; original files and private reference artifacts remain excluded from publication.


### Indexed entity creation and classname groups

New isolated tests exercise the original entity-creation path through factory creation, classname grouping and later unlinking, alongside the independent x64 implementation. Fresh builds each passed twice with zero warnings: 120 indexed creations and 337 index-state snapshots per run. Tests cover repeated classnames, explicit record requests, removal from the beginning/middle/end of groups, repeated removal and cleanup. The audit identified pointer-based classname grouping, which the x64 code preserves with native-width bindings; allocation-dependent original bucket numbers remain private comparison details. Complete original bucket state is checked separately against recorded pointer values. Timed network scheduling, complete entity destruction and full team-manager/rules/world/editor startup remain incomplete. Editor dependencies and build packages are unchanged; original files and private reference artifacts remain excluded from publication.


### Complete default teams and timed network scheduling

New isolated tests create the four default teams through the original registered creation path and compare them with independent x64 code. Fresh x86 and x64 builds each passed twice with zero warnings: 24 complete loads, 96 teams and 408 checked states per run. Tests verify names, indices, colors, scheduled deadlines, rescheduling, removal, ordering and cleanup. A discovered compatibility detail is preserved: removing a timer leaves its historical flag set, so actual queue membership must be checked separately. The manager owns its tracking list, while team and timer lifetimes remain separate. The reference uses an explicitly declared record-storage boundary; this does not implement the original engine allocator. Timer callback execution, complete entity destruction and full rules/world/editor startup remain incomplete. Editor dependencies and build packages are unchanged; original resources and private reference artifacts remain excluded from publication.


### Event payloads, callbacks and consuming cleanup

New isolated tests now create events, set integer fields, deliver them to the appropriate server or client listener and release their storage. Fresh x86 reference and independent x64 builds each passed twice with zero warnings. Sixteen delivered events per run cover signed split-screen contexts and extreme integer values; additional checks cover refused creation, forced creation, explicit deletion and empty inputs. Tests verify that callbacks see the expected names and values, and that firing consumes the event. Reference tests also authenticate the required console-control and per-thread storage lifetimes. Network broadcasting, other payload types, callback mutation and complete rules/world/editor startup remain incomplete. Editor dependencies and build packages are unchanged; original resources and private reference artifacts remain excluded from publication.


### Isolated server and engine reference composition

New test infrastructure lets the original server and engine coexist at different memory addresses in an isolated reference process. Tests independently verify every byte of the relocated server image, then execute 72 notification cases, including 12 real server-to-engine accessor calls per reference run. The existing independent x64 notification components produce matching results. Fresh x86 and x64 builds each passed twice with zero warnings; earlier event-delivery tests also remain passing. This closes a test prerequisite and does not add an original 32-bit dependency to the owned editor. The server runtime, remaining-time control and complete rules/world/editor startup still need verification. Editor dependencies and build packages are unchanged; original files and private reference memory images remain excluded from publication.


### Server time-limit control and remaining-time events

New isolated tests initialize the original server thread runtime alongside the engine runtime, construct the real time-limit control and execute the complete remaining-time event helper. Fresh x86 and independent x64 builds each passed twice with zero warnings. Checks cover negative time-limit resets, extreme integer values, floating-point rounding, one event refusal without subscribers and 32 successful event deliveries. Tests also verify control strings, callbacks, separate runtime ownership and cleanup. The owned implementation covers the tested pending-control and finite-clock configuration. Public server console registration, complete rules construction and full world/editor startup remain incomplete. Editor dependencies and build packages are unchanged; original resources and private reference images remain excluded from publication.


### Base rules construction and retirement

An isolated compatibility gate now executes the complete original base rules constructor and destructor and compares their behavior with independent native x64 logic. Both fresh test builds passed twice with zero warnings across 16 input profiles, totaling 64 isolated runs and 320 checked states. Tests cover signed client-limit clamping, buffer bindings, bounds reset data, early rules publication, clearing that pointer during destruction, system membership and storage cleanup. Original files are read-only throughout. This verifies a bounded prerequisite in an already-started system collection; the complete derived rules object, world startup and editor integration remain incomplete. The editor dependencies and current build packages are unchanged. Private reference code and memory evidence remain excluded from publication.


### Skill state and inherited constructor prerequisites

A new isolated gate verifies the skill getter, signed clamp and change notification through a fully constructed base rules object. Fresh x86 and independent native x64 test builds passed twice with zero warnings: 64 isolated runs, 640 settings and 960 checked states. Notifications occur after storing a changed effective value and are omitted for repeated values. Earlier base construction, ownership and cleanup checks still pass. Static review also identified the next constructor's command execution, console controls and voice-command file dependencies; these require further runtime verification. Full inherited construction and editor integration remain incomplete. Editor dependencies and current build packages are unchanged, and original files and private reference evidence remain excluded from publication.


### Configuration strings and control lifetime

Isolated tests now construct the original server and listen-server configuration controls and next-map control, exercise their complete string setters, and verify cleanup against independent native x64 behavior. Both fresh test builds passed twice with zero warnings, covering 264 settings and 288 states. Checks include copied strings, repeated values, buffer growth, retained capacity, numeric conversion, color parsing and release of owned storage. Earlier event and runtime tests remain passing. This closes another startup prerequisite; the voice-command loader, command execution and complete inherited rules construction still require verification. Editor dependencies and build packages are unchanged. Original files and private reference evidence remain excluded from publication.


### Server file parsing prerequisite for voice commands

Isolated tests now exercise the original server file loader, its separate KeyValues parser and complete parsed-tree cleanup against independent native x64 behavior. Fresh x86 and x64 test builds each passed twice with zero warnings across eight disposable file cases, including missing and empty files, nested data, repeated keys, long strings and multiple roots. Checks cover parsed results, retained parser state, storage ownership and cleanup. Earlier runtime, event and configuration tests remain passing. This verifies a prerequisite; full voice-command conversion, concept mapping, nested menu ownership and inherited startup remain incomplete. Editor dependencies and build packages are unchanged. Original files and private reference evidence remain excluded from publication.


### Complete bounded voice-command loading and ownership

An isolated gate now runs the complete original voice-command loader and compares it with independent native x64 logic. Both fresh test builds passed twice with zero warnings. Checks cover all 63 concept identifiers, nested menus, activity truncation, missing fields, unknown-concept warnings, the nine-item limit, repeated loading and exact nested buffer cleanup. Concept spellings and order match the corresponding prefix of the [official published SDK catalog](https://github.com/ValveSoftware/source-sdk-2013/blob/3e957b70b167929f120360115d359d1ecb4c1699/src/game/shared/mp_shareddefs.cpp). Original files remain read-only. This test uses an explicit empty vector input; composing it with actual base rules construction and completing inherited startup remain outstanding. The editor and its build packages are unchanged. Private reference binaries, assets, code dumps and runtime evidence remain excluded from publication.


### Actual base rules and voice ownership composed

A bounded isolated test now composes actual base rules construction and retirement with the verified voice-command loader. Twelve authored fixtures, including a repeated load, run while the base object is registered in both root-system collections. The test retires nested voice storage before the base object, then runs both captured collection cleanup callbacks. Independent native x64 logical state matches all 51 reference lifecycle states, and the test also preserves the previously verified event, configuration, time and voice-file outputs. Fresh x86 and x64 test builds each passed twice with zero warnings; both directly import only KERNEL32, and the x64 test runs without original runtime DLL inputs.

This verifies a bounded composition test, not full inherited rules or world startup, the remaining skill-command enqueue/execution helper, editor integration, or a complete native 64-bit SFM application. The complete editor and its build packages were unchanged. Original SFM files remain read-only, and private reference images and test artifacts are excluded.


### Bounded config execution and skill-helper research (2026-11-30)

New isolated tests exercise actual command-buffer initialization, client and console registration, queued callbacks, and config-file execution against disposable authored files. An independent native x64 config-execution profile matches original-engine observations and a separate Python expectation across three queue snapshots, with two runs of each freshly built target and zero compiler warnings. The comparison checks callback arguments/order, delayed commands, file-read count, and the original shared-argument-buffer recording-hook behavior. The native test uses no original runtime inputs.

A separate original-engine reference test now composes the complete skill-config helper with genuinely constructed base rules, its global processed-config table, a genuinely registered default skill control, and the real config executor/filesystem. Forced loading and subsequent nonforced skipping pass twice with zero warnings, alongside state preservation and cleanup checks. This is a pre-system-start fixture with an empty map name. The native skill-helper translation, broader config cases, started-system and inherited-constructor integration remain unverified.

These are isolated research components, not editor integration or complete SFM compatibility. All 543 editor dependencies are unchanged, so the retained experimental editor package is unchanged and was not rebuilt for this check. Original binaries, configs, assets, private disassembly and runtime evidence remain excluded.

### Native skill helper and inherited-construction reference (2026-11-30)

The bounded native x64 skill-helper test now matches four original-engine state
snapshots and an independent Python prediction, with two runs of each freshly
built target and zero compiler warnings. It verifies default skill configuration,
the processed-config skip, delayed callbacks and recording-hook text. The x64
test directly imports only KERNEL32 and runs without original runtime inputs.

A separate original x86 reference gate executes the complete inherited rules
factory and deleting destructor, including synchronous skill configuration,
deferred listen-server configuration and one authored voice-command menu. Its
fresh test build passed twice with zero warnings. This is a pre-system-start,
nondedicated reference fixture; complete native x64 inherited construction and
started-system/world integration are not yet verified. The newly added
`work/source_inherited_rules_candidate.h` is an unfinished, uncompiled candidate,
not an accepted implementation or editor feature.

The complete editor and its 543 source dependencies are unchanged. The current
published package is retained byte for byte; no editor rebuild or new runtime
test was performed for this synchronization. Private reference binaries, inputs,
disassembly and receipts remain excluded. Full SFM compatibility is incomplete.

### Current bounded rules and cache research (2026-12-01)

The November 30 note describing the inherited candidate as uncompiled is now
superseded by verified isolated native x64 construction and retirement tests.
The current bounded profile composes configuration, voice menus, round/final
rules, four authored teams, five event subscriptions, a typed rules registry
and a copied-data publication table. Native system membership references the
actual owner roots and checks registration and retirement before service cleanup.

Separate tests cover actual cache record/frame ownership and three-section
dispatch. The latest full rules initializer comparison freshly built original
x86 and independent native x64 test executables with zero warnings, repeated
each twice, and matched seven independent state streams. Forced initialization
drains pending listen/map configuration before a second skill configuration;
command ordering, queue ticks, file reads, recording hooks, whole-owner state
and cleanup are checked. The native test runs without original runtime inputs.

These are controlled research profiles, not complete world startup or editor
features. Native generic cache sections do not establish complete model-specific
cache clients. Broader pre-entity/world composition, standard entity lifecycle,
arbitrary scenes, failed/repeated initialization semantics, transactional failure
cleanup and application workflow compatibility remain unverified. Native logical
structures and observation formats are not the original C++ binary interface.

All 543 editor dependencies remain unchanged. The previously published editor
ZIP is retained byte for byte, with its previous 18 compiler warnings; this
synchronization performs no editor rebuild or new runtime/rendering test.
Original code arrays, provider binaries, assets, sessions, private receipts,
disassembly and local logs remain excluded. Some public reference scripts require
separately owned original installations and private historical evidence.


### Combined pre-entity callback composition (2026-12-01)

An isolated compatibility test now runs the configuration and final-rules
pre-entity callbacks together through their actual system dispatcher and three
cache scopes. Fresh strict original x86 and independent x64 builds each passed
twice with zero warnings. Eight independent output streams match, including
14 callback/cache observations, while earlier initialization, ownership and
cleanup checks remain passing.

This tests a controlled callback composition, not complete level loading. The
higher-level map-name allocation wrapper, world creation, model loading and
editor integration remain unverified by this gate. All 543 editor dependencies
are unchanged; the existing editor package and its 18 build warnings are retained.
Original binaries, private reference inputs and test records remain excluded.

### Map-name lifetime and auxiliary storage research (2026-12-02)

New isolated map-lifecycle comparisons cover copying two map names, releasing
the previous allocation, caller-buffer independence and reverse shutdown
callbacks through the actual registered roots and cache scopes. Fresh original
x86 and independent native x64 builds each passed twice with zero warnings,
matching nine independently checked state streams.

A separate auxiliary-storage comparison exercises 8,194 allocations across two
aligned slabs, free-list reuse, six dynamically allocated caller lists, retained
payload bytes and complete selected-storage cleanup. Fresh strict x86 and x64
builds each passed twice with zero warnings; the composed map/rules regression
was also freshly rebuilt and repeated. The native test uses full-width owned
pointers and no original runtime inputs. These are successful bounded profiles,
not general allocator failure, concurrency or binary-interface compatibility.

A static dependency audit identifies remaining standard-entity construction,
Spawn and retirement services. It executes no original modules and does not
establish working entity or world lifetimes. Actual engine entity-record
allocation, complete entity destruction, world startup and editor integration
remain incomplete. Original binaries, instruction arrays, assets, private
receipts and disassembly remain excluded. All 543 editor dependency hashes are
unchanged; this publication retains the existing experimental editor ZIP and
its 18 recorded compiler warnings without rebuilding or repeating runtime tests.


### Map-memory and occupied-cache prerequisites (2026-12-02)

New isolated tests execute the original global server constructor and registered
cleanup, checking its owned buffer and confirming that this constructor alone
does not allocate map entity records. A separate original x86/native x64
comparison verifies real OS-backed map memory: reservation, commit growth,
rewind, reset, recommit and release. Both fresh builds passed twice with zero
warnings, with 16 independently checked states and full committed-byte checks.

An original-only occupied-cache test verifies 14 states and three eviction
callbacks, including held-record protection, generation invalidation before
notification and immediate eviction on the last public unlock. Its fresh x86
build passed twice with zero warnings. The corresponding native cache-budget
policy is still pending; this does not establish complete native map startup.
These are previous bounded test results, not tests rerun by publication.

All 543 editor dependencies remain unchanged. The experimental editor package
and its 18 previous compiler warnings are retained without a rebuild or new
runtime tests. Full entity/world lifetimes and application compatibility remain
incomplete. Original binaries, assets, instruction arrays, private fixtures,
receipts and disassembly remain excluded from publication.


### Native cache-budget, memory composition and server storage (2026-12-02)

The native occupied-cache budget policy now passes a bounded comparison with
the original reference: 14 states and three eviction callbacks, including
held-record protection and last-unlock eviction. Fresh strict native builds
and the retained ownership/frame regression passed with zero warnings.

A separate original x86/native x64 comparison composes actual OS-backed map
memory setup/reset with occupied cache management across five heap profiles.
Both fresh builds passed repeated runs with zero warnings. Another isolated
comparison verifies the server storage member, its shared allocation, four
precache entry groups, borrowed payload use counts and cleanup in seven states.
Both fresh builds passed twice with zero warnings. Native ownership uses
full-width pointers without original runtime inputs. These are previously
recorded bounded tests, not tests rerun during this publication.

This does not establish a complete native server, map-name whitelist loading,
entity/world lifetimes or editor integration. Original layouts and addresses
in reference probes are research observations, not a native binary interface.
All 543 editor dependencies remain unchanged; the retained experimental editor
ZIP and its 18 previous compiler warnings are unchanged. No editor rebuild or
new runtime/rendering test was performed. Private original code, fixtures,
assets, sessions, disassembly and local evidence remain excluded.

### Whitelist rules, real file parsing and checksum ownership (2026-12-02)

Three additional isolated comparisons cover populated whitelist rule ownership
and relative lookup, actual file parsing composed with rules, and real disk
enumeration/read/checksum caching. Each recorded gate freshly compiled strict
x86 reference and independent native x64 tests, with zero warnings and two runs
of each target. The checksum gate checks 22 states, 21 actual checksums, 93 policy
considerations and 3,624 cache queries per run against independent expectations.
Native code owns its rule and cache storage and runs without original runtime
inputs. Publication checked these existing receipts and executable identities;
it did not rerun those compatibility tests.

The checksum comparison explicitly configures file tracking once through the
real filesystem API. Its initially unconfigured state produces no cached
checksums. This does not establish the original application's default tracking
configuration. The admitted profile uses one directory search root and ordinary
ASCII paths; broader disk-allow and absolute-path policy, retained callback
services, complete map/server/world startup and editor integration remain
unverified. All 543 editor dependency hashes are unchanged, so the experimental
editor ZIP is retained byte for byte with its 18 previously recorded compiler
warnings. No editor rebuild or new runtime/rendering test was performed.
Original binaries, assets, sessions, instruction arrays, disassembly, private
fixtures and local receipts remain excluded from publication.


### Effective whitelist policy and interface binding research (2026-12-02)

Recorded isolated comparisons now cover effective disk/checksum policy and
absolute-to-relative conversion within a declared single-directory ASCII path
profile. A separate console-control comparison verifies genuine registration,
string/numeric state and cleanup; positive signed integer values enable trace
output. Fresh strict reference x86 and independent native x64 builds in those
recorded gates passed repeated runs with zero warnings.

The generic interface acquisition/history comparison uses two genuine copied
filesystem providers in private reference processes. Eight recorded runs cover
two profiles in both architectures, checking all 56 catalog cells and persistent
connection records, with zero build warnings. Native code owns full-width binding
records but borrows stable provider cells. Test-only native facet identities do
not implement the original asynchronous or queued filesystem APIs. An added
static startup audit does not execute the original application. The whole-engine
Connect reference probe is work in progress and has no accepted passing receipt;
its presence in the snapshot does not establish native engine startup.

These are previously recorded bounded component tests, not tests rerun during
publication. Complete native map/server/world startup and editor integration
remain incomplete. All 543 editor dependencies remain unchanged; the retained
experimental x64 ZIP and its 18 previous compiler warnings are unchanged. No
editor rebuild or new runtime/rendering test was performed. Original binaries,
assets, sessions, instruction arrays, disassembly, private inputs and receipts
remain excluded.


### Filesystem startup and reporting-owner research (2026-12-02)

Recorded isolated comparisons now cover actual CRT-backed document reads,
filesystem section selection, startup path policies, inline VPK v1 archive
lookup, addon-list maintenance, and process environment/symbol-path ownership.
The whole search-setup reference also has a passing bounded receipt using real
private providers. These remain research components, not a complete native
filesystem or an editor improvement.

A fresh x86 reference/native x64 reporting-ledger comparison passed four runs
with 15 independently predicted states each and zero compiler warnings. The
original reference registers six genuine Steam callbacks and removes them before
unloading. Its Steam-unavailable profile is observed, not replaced with fake
success. The native ledger owns reporting labels and full-width record pointers;
it does not implement Steam integration or native whole-engine startup.

The complete public/outer startup reference now has an accepted bounded receipt:
eight fresh x86 processes cover four declared profiles with zero build warnings.
It executes the original public startup and complete outer routine using private
providers, real file reads, filesystem tracking and an isolated disposable
registry branch. This supersedes the earlier work-in-progress status. It does
not establish native full startup, ordinary complete bootstrap, successful Steam
or language-rewriting routes, or full map/server/world/editor compatibility.
Original environment destruction and some failed-load cleanup remain unverified;
explicit test-host disposal must not be described as original application cleanup.
Historical research tests require private inputs deliberately not published.

All 543 editor dependency hashes remain unchanged. The retained experimental
x64 package and its 18 previously recorded compiler warnings are unchanged; no
editor rebuild or new rendering/runtime test was performed by publication.
Original binaries, machine-code arrays, assets, sessions, dumps, private fixtures,
local evidence and handoff metadata remain excluded.


### Whitelist elapsed-reporting arithmetic checked (2026-12-02)

A recorded isolated comparison freshly compiled x86 reference and independent
native x64 tests, with zero warnings and two repeats per architecture. Each
comparison checks 1,097 timestamp pairs, including 16 genuine private-provider
clock pairs per reference run, against an independent arithmetic prediction.
The native helper preserves the original first-sample float32 rounding before
subtracting and truncating signed elapsed seconds. It consumes supplied clock
samples; it is not a native clock backend or a complete caching implementation.
Only finite nonnegative monotonic samples within the declared signed result
range are covered. The whole map-name whitelist routine remains unexecuted.

Publication checked the existing receipts and executable identities; these tests
were not rerun during publication. All 543 editor dependency hashes are unchanged.
The experimental x64 ZIP and its 18 previous compiler warnings are retained; no
editor rebuild or new runtime/rendering test was performed. Original binaries,
instruction arrays, game assets, sessions, disassembly, private fixtures and local
evidence remain excluded. Full application compatibility remains incomplete.

### Retained model/material ownership and GPU retirement (2026-12-04)

Prepared scenes now carry explicit session-generation and sample identities and
owned model provenance. The renderer validates those associations. GPU material
retirement waits for completed submissions and releases dependent descriptors
before images. Recorded focused CPU failure tests and real-device triangle
readbacks exercise these boundaries; they do not establish full editor rendering
parity or total GPU memory behavior. Vulkan validation layers were unavailable
in the recorded triangle test.

Separate owned material/model capture candidates retain ordered proxy results,
typed texture references and model/sample ownership after callback/store lifetime.
Their recorded tests include allocation-failure rollback and cross-sample/generation
rejection. Material definitions and selection geometry in the composed test are
authored fixtures, not evaluated benchmark materials. These CPU packets are not
yet converted into editor shader inputs. Runtime entity presence remains unknown;
injected entity observations are refused. Complete native SFM compatibility is
still incomplete.

Publication freshly rebuilt the complete AMD64 PE32+ editor using the existing
build script: 18 compiler warnings, zero errors. Its owned shader package was
validated; interactive startup, rendering and original SFM pixel comparisons were
not rerun in this publication. Original binaries/assets/sessions, native instruction
arrays, private receipts and local metadata remain excluded.

### Evaluated material conversion work in progress (2026-12-04)

New separate candidates capture decoded mesh-to-visit associations and convert a
restricted white-modulation UnlitGeneric packet into owned renderer inputs.
Different texture-index visits retain separate output material slots even when
resource names alias. Alpha, affine UV matrices and explicit texture frames are
projected; unsupported fields and shader routes refuse conversion. These sources
are experimental and are not enabled in the editor.

Verification of the current revision is unfinished. Local CPU and capture-regression
executables were compiled, but their updated runtime checks have not been accepted.
The new composed GPU probe failed compilation with missing graph-helper declarations
(for example namedAttribute and hierarchySingleReference); there is no successful
GPU executable/readback for this candidate. PASS strings in test source describe
intended assertions, not completed verification. Feature work remains paused.

All editor source dependencies still match the previously published build.
The experimental editor ZIP is retained byte for byte; no complete-editor rebuild
or runtime test was required or performed for this source-only publication.
Its previously recorded 18 compiler warnings remain. Original assets, sessions,
binaries, instruction arrays, private logs and local metadata remain excluded.
