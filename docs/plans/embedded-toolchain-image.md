# Plan: Embedded Toolchain Image for a Single-Binary `craft`

**Status:** Proposed implementation plan
**Date:** 2026-12-24
**Depends on:** `paths_find` / toolchain-root discovery (`compiler/src/driver/paths.c`), module resolution and interface cache (`compiler/src/sema/modules.c`, `sci_read.c`, `sci_write.c`, `stale.c`), build/link paths (`compiler/src/driver/build_run.c`, `link_run.c`, `cmd_build.c`), `std/math` conditional imports (`std/math.craft`)
**Related:** `compiler/docs/architecture.md`, `spec/modules-and-tooling.md`, `spec/language.md` §3.3, `docs/plans/std-prototype-v2.md`

---

## 1. Objective

Build a `craft` binary that can be copied to another directory or machine and still run without a checked-out `compiler/` tree or an installed Craft directory:

```sh
cp compiler/build/craft /tmp/craft
cd /tmp
/tmp/craft check hello.craft
/tmp/craft build hello.craft -o hello   # still uses the host C compiler
./hello
```

The binary carries a read-only **embedded toolchain image** containing:

- `prelude/*.craft` and generated prelude units;
- `std/**/*.craft` and matching prebuilt `std/**/*.crafti` interfaces;
- `targets/*.target` and target presets;
- `runtime/include/craft_*.h` runtime headers;
- runtime archives required by the C linker (`libcraft.a`, `libsc_math_*.a`, etc.), or the runtime C sources needed to build them into a cache.

The toolchain root discovery order becomes:

1. explicit `--std-dir PATH` / `CRAFT_HOME` (and explicit runtime overrides),
2. a real toolchain root beside the executable or above the current directory (source checkout, installed tree),
3. the embedded image.

This preserves editable source-checkout development while making a copied/installed binary self-contained.

---

## 2. Non-goals

- **Bundling a C compiler or backend.** `craft build` still invokes the host `cc` for generated C; a true zero-dependency compiler needs a direct object-code backend and is out of scope. `craft check`, `fmt`, `doc`, `lsp`, and `--emit-c` can work without `cc`.
- **Embedding user files.** `meta.embed` / `meta.embed_str` continue to resolve files relative to the user’s working/project root; only toolchain-owned files are embedded.
- **Cross-target runtime archives in one universal binary (first version).** The release for target `T` embeds runtime artifacts for `T` (and optionally the built host target set). Cross-compiling to an unbuilt target still requires `--runtime-dir` / an installed runtime tree; multi-target releases can embed multiple target archives later.
- **Changing package/workspace resolution.** `craft.toml` / package-scoped imports remain a separate proposal.
- **Making generated interfaces writable.** Embedded std interfaces are read-only; writable caches use `--sci-dir`, `--build-dir`, or a user cache directory.

---

## 3. Current Constraints

The current implementation assumes a filesystem toolchain root:

- `paths_find()` locates a root by `CRAFT_HOME`, executable-relative directories, or walking up from the cwd, then sets `std_dir = root/std`, `prelude_dir = root/prelude`, `rt_include = root/runtime/include`, `rt_lib = root/build/rt`, etc.
- `fs_read_all`, `fs_exists`, `fs_realpath`, `fs_size`, and `fs_mtime` in `sema/fsutil.c` are the central file helpers used by module loading, the prelude loader, `cinclude` translation, target loading, and the interface reader/writer.
- `ensure_current` may rebuild and write `.crafti` beside a source unit or under `--sci-dir`; interface staleness checks source path/size/mtime/hash.
- `modules_search` searches quoted relative → `-I` directories → `std_dir`, stripping `std/` only in the std root.
- `cmd_build` / `link_run` pass real header and archive paths to the external C compiler/linker (`-I ...`, `libcraft.a`, `libsc_math_*.a`).
- Target presets are read from `target_dir`; the prelude is read from `prelude_dir`; neither is embedded today.

Embedding only `std/*.craft` is therefore insufficient: the prelude, target table, interfaces, runtime headers, and runtime link inputs are all needed for the full CLI.

---

## 4. Architecture

### 4.1 Embedded image format

Generate one deterministic C translation unit (or object) with a sorted table:

```c
typedef struct ScEmbedFile {
    const char *path;          /* canonical toolchain-relative path, e.g. "std/vec.craft" */
    const uint8_t *data;
    uint32_t len;
    uint32_t flags;            /* source / interface / target / header / archive */
    uint64_t hash;             /* FNV-1a or SHA-256 prefix for integrity/debug */
} ScEmbedFile;

extern const ScEmbedFile sc_embed_files[];
extern const uint32_t sc_embed_nfiles;
extern const char sc_embed_build_id[];   /* content hash of the image */
```

Rules:

- Paths are normalized, relative, slash-separated, and sorted bytewise. No `..`, absolute paths, or duplicate entries.
- Data may be stored as generated C byte arrays, assembler `.incbin` objects, or compressed blobs. The first implementation uses raw generated arrays (portable, no new dependency; startup does not decompress).
- The image build ID is a hash over `(path, length, content)` and is used for cache directory names and mismatch diagnostics.
- A manifest table records which interface files pair with which source hashes, so the compiler can prove an embedded `.crafti` matches its embedded `.craft`.
- The image is generated only for release/install builds (`CRAFT_EMBEDDED=1`, default for `make install` / release targets); development builds may continue to use disk directly, with an opt-in embedded build for testing.

### 4.2 Tool filesystem abstraction (`ToolFS`)

Add a small read-only abstraction over toolchain paths, implemented in a new `compiler/src/base/toolsfs.[ch]` (or a `sema/fsutil` extension):

```c
bool tsfs_read(const char *path, char **data, size_t *len);        /* malloc'ed bytes */
bool tsfs_stat(const char *path, uint64_t *size, uint64_t *mtime, uint64_t *hash);
bool tsfs_exists(const char *path);
char *tsfs_realpath(const char *path);
bool tsfs_is_embedded(const char *path);
```

Path handling:

- `Paths` gains `bool embedded;` and a virtual root marker (for example `@embed`), or the existing root string plus `embedded` flag. Paths under the root are normalized relative to the toolchain root before lookup: `std/vec.craft`, `prelude/core.craft`, `targets/linux-x86_64.target`, `runtime/include/craft_base.h`, `runtime/lib/libcraft.a`.
- **Lookup precedence:** explicit overrides (`--std-dir`, `CRAFT_HOME`, `--runtime-dir`) → real filesystem root discovered by `paths_find` → embedded image. A source checkout therefore remains editable and wins over its own embedded fallback; a copied binary with no real root uses the image.
- `fs_read_all`, `fs_exists`, `fs_realpath`, `fs_size`, and `fs_mtime` route toolchain-root paths through `ToolFS`; user/project paths continue to use the real filesystem directly. A path is toolchain-owned when it is under `std_dir`, `prelude_dir`, `target_dir`, or `rt_include`/`rt_lib`.
- `tsfs_stat` for embedded entries returns a stable synthetic mtime (for example `0`) and the manifest source hash. `tsfs_realpath` returns the canonical virtual path (for example `@embed/std/vec.craft`), and `fs_is_regular` reports true for embedded files.

### 4.3 Embedded interfaces and staleness

Embedded std units ship both source and prebuilt `.crafti`.

- `ensure_current` detects `tsfs_is_embedded(source_path)`. It validates the manifest source hash against the embedded `.crafti` metadata, compiler build ID, and target/config-dependent interface clauses. When valid, it uses the embedded interface directly without writing anything.
- When the embedded interface is missing or stale (for example after a compiler development change), it compiles the embedded `.craft` source in memory. If `--sci-dir`/`--out-dir` is writable it may cache the result there; otherwise the rebuilt interface lives only in the process cache for the run.
- `fs_mkdirs`/write paths are never allowed to target the virtual root. Attempts to write a rebuilt interface beside an embedded source redirect to the configured sci directory or fail with a clear diagnostic if no writable cache is available.
- Interface dump/equality tests run against both disk and embedded interfaces; the generated image must produce byte-identical `.crafti` outputs for the embedded source set.

### 4.4 Runtime headers and link archives

The external C compiler and linker need real filesystem paths. Do not attempt to pass `@embed/...` paths to `cc`.

- Keep embedded `runtime/include/craft_*.h` and runtime archives (`libcraft.a`, `libsc_math_*.a`) in the image as read-only inputs.
- At the first `craft build` that needs runtime inputs, materialize the needed subset into a content-addressed cache:
  - `$CRAFT_CACHE_DIR` if set;
  - else `$XDG_CACHE_HOME/craft/runtime/<build-id>/`;
  - else `$TMPDIR/craft-runtime-<uid>/<build-id>/`.
- Extraction is atomic (write temp + rename, lock or tolerate concurrent writers), verifies stored lengths/hashes, and reuses an existing complete directory on later builds.
- `paths.rt_include` and `paths.rt_lib` point to the extracted directory for compiler/link invocations. Link inputs and header `-I` flags are passed to `cc` exactly as today.
- If extraction is impossible (no writable cache), `craft check`, `--emit-c`, `fmt`, `doc`, and `lsp` still work from the image; `craft build` reports a clear error naming the cache directory or asking for `--runtime-dir`.
- For `craft build` with a real source checkout/install, the real runtime tree wins and no extraction occurs.

### 4.5 Build and image generation

Add a build step in `compiler/mk/embedded.mk`:

1. Build the host `craft` compiler.
2. Generate/refresh the toolchain image inputs:
   - generated prelude files (`ints.craft`, `laws.craft`) are already checked in and verified by `check_prelude.sh`;
   - compile/prebuild `.crafti` for every `std/**/*.craft` and prelude unit with the just-built compiler (or reuse verified cached interfaces from the build tree);
   - collect `targets/*.target`, `runtime/include/*`, and built runtime archives for the selected target(s).
3. Run `compiler/tools/gen_embed_image` (small C or Python build tool) over the sorted input manifest, emitting `compiler/build/embedded_image.c` (or `.o`).
4. Link `embedded_image.o` into `craft`. The generator records the build ID and source↔interface hashes.
5. `make -C compiler` remains a disk-toolchain development build by default; `make -C compiler embedded` / release packaging links the image. Tests run both modes.

Because the compiler itself is needed to generate `.crafti` files before embedding, the build graph uses the already-built stage-0 `craft`; no bootstrap deadlock is introduced.

### 4.6 Targets and prelude

- `target_load` reads `targets/<name>.target` through `ToolFS`, so `--target` presets work in a copied binary without a target directory.
- `find_prelude_dir` / prelude loading use the embedded `prelude/` entries when no real prelude directory exists. The built-in prelude protocol/type machinery is compiler code and is unchanged.
- `std/target` conditional compilation sees exactly the same embedded target constants as disk; the embedded image is built per toolchain build and records target files in its manifest.

### 4.7 Diagnostics and overrides

- Add a diagnostic/help path that reports the selected toolchain root and whether it is `(embedded)` or a real directory; `--print-search-paths` (or existing verbose build reporting) should show the source and cache paths.
- `--std-dir` and `CRAFT_HOME` continue to override; if a user supplies a disk std directory, embedded std is not mixed in implicitly.
- `CRAFT_EMBEDDED=0` (or a build-time flag) may disable embedded fallback for debugging; `CRAFT_EMBEDDED=1` can force embedded use in tests.
- Errors from missing embedded entries name the virtual path and image build ID, and never claim a real filesystem path was searched.

---

## 5. Staged Delivery

### Stage 1 — Read-only embedded prelude/std/targets for `check`, `fmt`, `doc`, `lsp`

Deliverables:

- `ScEmbedFile` table, `ToolFS` read/stat/exists layer, virtual-root path normalization in `paths_find`/`fsutil`.
- Image generator and `embedded` make target with prelude, std `.craft`, targets, and runtime headers.
- `ensure_current` read-only embedded source/interface handling.
- Tests: copy `craft` into an empty temp directory with no `compiler/`; run `craft check` on programs using `std/io`, `std/vec`, `std/math`, `std/str`, conditional imports, and `meta`; verify `craft fmt`, `craft doc`, and `craft lsp` basic invocation; verify `--std-dir` and source-checkout disk precedence.

### Stage 2 — Embedded prebuilt `.crafti` and cache semantics

Deliverables:

- Generate and embed matching `.crafti` files with source hashes; skip rebuilding when valid; redirect/fallback when invalid.
- Interface byte-equality and staleness tests across disk and embedded modes.
- Test copied binary with a read-only HOME/tool directory and with `--sci-dir` writable; verify no writes beside virtual sources.

### Stage 3 — Embedded runtime headers/archives and `craft build`

Deliverables:

- Embed runtime headers and target runtime archives; content-addressed extraction cache with atomic/parallel-safe materialization.
- `link_run`/`cmd_build` use extracted paths; `--runtime-dir` override.
- Tests: copied binary runs `craft build` for hello and std-using programs with host `cc`; run output matches disk build; missing-writable-cache diagnostic; second build reuses cache; parallel builds do not corrupt cache.

### Stage 4 — Packaging, CI, and documentation

Deliverables:

- Release/install build defaults to embedded image; `make -C compiler embedded` documented; `README`/tooling docs mention single-binary behavior and `cc` requirement.
- CI matrix builds both disk and embedded `craft`; runs full conformance and copied-binary smoke tests for `check`, `build`, `fmt`, `doc`, and `lsp`.
- `--print-search-paths` / build-report fields show `embedded` vs disk and runtime cache location.
- Multi-target image format extension point documented (target-keyed runtime entries).

---

## 6. File-Level Implementation Map

| Area | Files |
|---|---|
| Image format and generator | `compiler/src/base/embedfs.c/h` (new), `compiler/tools/gen_embed_image.c` or `.py` (new), `compiler/mk/embedded.mk` (new) |
| Toolchain paths | `compiler/src/driver/paths.c/h`, `compiler/src/sema/fsutil.c/h`, `compiler/src/sema/modules.c`, `compiler/src/sema/prelude.c`, `compiler/src/driver/target_preset.c` |
| Interface cache | `compiler/src/sema/sci_read.c`, `sci_write.c`, `stale.c`, `compiler/src/sema/modules.c` |
| Runtime extraction | `compiler/src/driver/link_run.c`, `compiler/src/driver/cmd_build.c`, `compiler/src/driver/build_run.c`, `compiler/src/driver/cmd_link.c` (or a shared `runtime_cache.c/h`) |
| Diagnostics/reports | `compiler/src/driver/options.c/h`, `compiler/src/driver/report.c`, `compiler/src/driver/cmds.c` |
| Tests | `compiler/tests/embedded/run.sh` (new harness), unit tests for `embedfs` lookup/normalization, copied-binary CI smoke script |
| Docs | `compiler/docs/architecture.md`, `spec/modules-and-tooling.md` (if search-root/override wording changes), `README.md` build/packaging note |

---

## 7. Acceptance Criteria

1. A copied `craft` executable in an empty directory, with no adjacent `compiler/`, `std/`, `prelude/`, `targets/`, `runtime/`, or installed Craft tree, passes:
   - `check` on programs importing std modules, including conditional imports and `std/math`;
   - `build` with a host `cc`, producing a runnable binary whose output matches a disk-built binary;
   - `fmt`, `doc`, and basic `lsp` invocation.
2. Embedded `std`/`prelude` source and interface paths never attempt writes inside the image; read-only and unwritable cache environments behave as specified.
3. Explicit `--std-dir`, `CRAFT_HOME`, and `--runtime-dir` overrides take precedence exactly as documented; source-checkout development still picks up edits to disk std files.
4. The image is deterministic: rebuilding from the same manifest yields the same build ID and identical file bytes; manifest path traversal/duplicate/corruption checks reject malformed images.
5. Full compiler conformance, unit tests, `hdrcheck`, and book/spec checks pass with both disk and embedded builds.
6. A failure to materialize runtime archives reports a clear, actionable diagnostic for `craft build`, while non-build commands remain functional.

---

## 8. Risks and Open Questions

- **Image size:** prebuilt runtime archives dominate binary size. Mitigation: store per-target archives as separate linked objects or compressed payloads; expose a minimal embedded set and optional `--runtime-dir` for cross targets.
- **Staleness rules:** embedded interfaces must invalidate correctly on compiler/target changes. The manifest must include all inputs that currently affect `.crafti` validity; tests should deliberately mutate the image build ID and target configuration.
- **Concurrent extraction:** multiple `craft build` processes may extract runtime files simultaneously. Use lock files or atomic rename with content verification; never delete a cache directory in use.
- **Dev vs release behavior:** a release binary copied inside a source checkout may find a different disk std tree. The documented rule (explicit override → real root → embedded) is intentional; a diagnostic should print which root was chosen.
- **Cross-target support:** whether one binary embeds all target presets/archives or one target set is a packaging decision; the image format is target-keyed so either can be added without changing the loader.
