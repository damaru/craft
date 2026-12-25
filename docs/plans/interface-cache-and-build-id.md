# Plan: Content-Addressed User Interface Cache and Compiler Build ID

**Status:** Proposed implementation plan
**Date:** 2026-12-25
**Related:** `docs/plans/embedded-toolchain-image.md`, `spec/modules-and-tooling.md` §5, `compiler/src/sema/build_order.c`, `compiler/src/sema/stale.c`, `compiler/src/driver/options.c`, `compiler/src/driver/version.h`

---

## 1. Objective

Move default `.crafti` interface storage out of source trees and into a per-user cache, keyed by source/configuration/compiler identity, while keeping explicit `--sci-dir` behavior for tests and reproducibility.

```text
Default cache:
  $XDG_CACHE_HOME/craft/interfaces/<shard>/<hash>.crafti
  (or ~/.cache/craft/interfaces/...)

Per-entry metadata:
  compiler build ID
  interface format version (SCI_VERSION)
  target configuration hash
  semantic option hash
  source content hash
  imported-interface closure hash
```

Add a generated compiler build ID so two compiler builds with the same semantic version are not treated as interchangeable.

---

## 2. Non-goals

- Sharing cache entries across machines/users.
- Caching compiled object files or generated `.c` files (only `.crafti` interfaces).
- Changing the `.crafti` grammar or removing `--sci-dir` / `--no-rebuild`.
- Replacing the embedded-toolchain image (`docs/plans/embedded-toolchain-image.md`); this plan supplies the writable cache layer for source and generated interfaces.
- Installing or upgrading the C compiler/runtime archives.

---

## 3. Compiler build identity

### 3.1 Build ID

Add a generated constant in a new `compiler/build/gen/build_id.c` (included through a new `compiler/src/driver/build_id.[ch]`):

```c
extern const char sc_compiler_build_id[];   /* e.g. "0.1.0+g3f2a9c1+<hash16>" */
```

Inputs to the hash:

- `CRAFT_VERSION` (`driver/version.h`)
- `SCI_VERSION`
- Git commit if available (`CRAFT_GIT_COMMIT`), otherwise `unknown`
- compiler build profile (`debug`, sanitizer, release) and C compiler identity/flags that affect behavior
- deterministic hash of compiler sources/headers (paths sorted; content concatenated with lengths), or a checked-in/generated stamp when Git is unavailable
- runtime ABI version markers (`SC_OS_ABI`, `SC_THREAD_ABI`, `SC_GC_ABI`, etc.)

The build ID must be deterministic when source and build inputs are unchanged and must never include timestamps or absolute build paths.

### 3.2 Exposure

- `craft --version` prints `craft 0.1.0+g<commit>+<hash16>`.
- `craft --help`/report shows the full build ID once.
- `.crafti` records the build ID in a new metadata record (or versioned header line) and `sci_stale` treats a mismatch as `SW_VERSION`.
- A new `craft info` field/API may expose it if needed; tests use `--version` and the report.

`CRAFT_BUILD_ID` may be overridden at build time only for explicit reproducible builds/package builders; the default hash generator is the source of truth.

---

## 4. Cache location and selection

### 4.1 Precedence

1. **Explicit `--sci-dir DIR`** — exact existing behavior; interfaces written/read under `DIR` using current relative layout. Used by tests, reproducible builds, and `craft compile`/`check` workflows that need discoverable interfaces.
2. **Explicit `--cache-dir DIR` / `CRAFT_CACHE_DIR`** — user-selected cache root; interfaces stored content-addressed under it.
3. **Default user cache** — `$XDG_CACHE_HOME/craft` if set, else `$HOME/.cache/craft`.
4. **Fallback** — if the cache root cannot be created/written, write under `--build-dir` (if available) or compile in memory; a cache failure must be a note, not a build failure.

`--no-cache` disables persistent cache reads and writes; a build-local in-memory cache still avoids duplicate work within one process.

### 4.2 On-disk layout

```text
<cache-root>/interfaces/<first-two-hex>/<hash>.crafti
<cache-root>/locks/<first-two-hex>/<hash>.lock
<cache-root>/tmp/
```

- `<hash>` is lowercase hex (SHA-256 or BLAKE2s; choose one dependency-free implementation already present in `hash.c` if possible) over the key material in §5.
- Shard directories keep directory sizes bounded.
- No full-path slug is part of the identity. If a human-readable name is desired in diagnostics, keep a separate `name`/`rel` field inside the interface metadata or a sidecar, never in the key.
- Path length is bounded (64 hex chars + `.crafti`).

### 4.3 Directory permissions and cleanup

Create cache dirs with `0700`, entries with `0600`. `craft cache clean` removes unreferenced entries older than a configurable age; `craft cache verify` validates format/build ID/hash and deletes corrupt entries. Cleanup is never required for correctness.

---

## 5. Cache key and metadata

### 5.1 Key inputs

Hash canonical concatenation of:

- compiler build ID
- `SCI_VERSION`
- target configuration canonical text (`tcfg_text`/equivalent) including arch/os/endian/layout/bindings/capabilities/simd/features/cflags that affect interfaces
- semantic options that affect interface contents/type checking (`--release` if relevant, `--freestanding`, GC/OS/math/thread binding, `--target-key`, `--embed-allow` if it affects embeds, `--test-mode` if different)
- canonical source path identity relative to the project root (see module canonicalization) + source SHA-256 and byte length
- imported interface keys/closure hashes (sorted by import relation/path)
- embedded file hashes referenced by the unit (`meta.embed`/`embed_str`)
- cinclude metadata hash (header path/content/macros/CC identity) if the unit has cinclude

Two source copies with identical content/config and relocatable relative paths should share a cache entry. If absolute paths enter interface contents, either normalize them to project-relative/source-relative paths or add the absolute project root to the key (accepting less sharing).

### 5.2 Interface metadata header

Keep the existing `(sci N)` version line and add records:

```text
(sci 3)
(build "0.1.0+gabc123+0123456789abcdef")
(unit "qwen4/model.craft" "sha256:...")
(cfg "<cfg-hash>")
(deps ("gguf.craft" "<hash>") ...)
```

For compatibility, old interfaces without build ID are stale (`SW_VERSION`) and rebuilt. `sci_read` must reject unknown future format versions cleanly.

### 5.3 Staleness

`sci_stale` continues to compare recorded source/import/config/embed/cinclude data; add build ID comparison first. A cache lookup by key is an optimization: if a file exists, still validate its metadata and content before use. A cache miss computes the key, builds the unit, then atomically stores the interface.

---

## 6. Concurrency, atomicity, and failure handling

- Writers write to `<cache-root>/tmp/<pid>-<nonce>.tmp`, `fsync` optionally, then `rename` into place.
- Readers open only complete entries; a truncated/corrupt entry is treated as a miss and may be overwritten.
- Use per-entry lock files with O_EXCL/create-new semantics and stale-lock timeout, or rely on atomic rename plus idempotent rebuilds; avoid global locks.
- `craft build -j N` worker processes share the cache safely; duplicate concurrent builds of the same unit are allowed (last writer wins) and must not corrupt entries.
- If `OPEN`/`mkdir` fails with permission/read-only errors, disable cache writes for the process and continue.
- Do not cache units with errors; diagnostics and `.fnsum` sidecars remain build-dir artifacts.

---

## 7. CLI and driver changes

- `Options`: add `cache_dir`, `no_cache`; retain `sci_dir`.
- `opt_table`: `--cache-dir DIR`, `--no-cache`; document `CRAFT_CACHE_DIR`.
- Path resolution: `iface_path_for` / `iface_path_read` need a read path and write path:
  - explicit `--sci-dir`: existing `out_dir/rel.crafti` path.
  - cache mode: compute key, return `<cache>/interfaces/xx/<hash>.crafti`; also retain `rel`/source identity for diagnostics/staleness and `import_rec` path display.
- `ensure_current`: try cache read first (by key); on miss, check source/build-plan staleness, compile unit, write atomically to cache.
- Build plan (`build_plan.c`): node identity remains real source path; interface path for staleness/hash uses the cache key; no changes to dependency order.
- `sci_write.c`: write build ID/config/source/dependency records; keep paths relative/deterministic.
- Tests and build scripts: when a test expects a `.crafti` next to a source or in `--sci-dir`, it already passes `--sci-dir`; set `CRAFT_CACHE_DIR` to a temp directory in test harness so tests don't touch the developer cache. Add cleanup trap.
- `cmd_api`, `cmd_check`, `cmd_build`, `cmd_link`, `cmd_compile`, `cmd_test`, `cmd_doc`: propagate new options into `SemaOpts`.

---

## 8. Migration

1. Add build ID generation and `--version` output; no cache change yet.
2. Add cache metadata parsing/writing + build ID staleness check so old `.crafti` files rebuild once.
3. Implement key computation + cache path helpers + atomic read/write; keep `--sci-dir` path unchanged.
4. Flip default (no `--sci-dir`) to cache mode; retain in-tree `.crafti` only via explicit `--sci-dir` or a `--in-tree-sci` compatibility option if tests/users need it.
5. Add `craft cache clean/verify` and `--no-cache`.
6. Update `spec/modules-and-tooling.md`, `compiler/docs/architecture.md`, README, and embedded-image plan notes.

Existing `.crafti` files in repos remain ignored; no repository migration required. Developers can delete them; a stale old interface with old version/build ID is rebuilt.

---

## 9. Verification

- Unit tests: key determinism (same inputs → same hash), config/build ID/path variation changes key, atomic writer/reader corruption handling, stale lock/cache fallback.
- CLI tests: default cache writes under `CRAFT_CACHE_DIR`, no files created next to source; `--sci-dir` still writes exact requested path; `--no-cache` writes nothing; read-only cache directory does not fail a build; `--version` includes build ID.
- Build tests: edit source → new cache key/staleness; touch unchanged source does not rebuild; change target/binding/compiler build ID rebuilds; concurrent `-j 8` builds share cache without corruption; `craft check` and `craft build` agree on diagnostics and interface use.
- Conformance: full suite with `CRAFT_CACHE_DIR` pointed at a temp directory; run twice to exercise warm cache.
- Embedded toolchain: verify prebuilt embedded interfaces use the same version/build ID checks and read-only embedded mode can fall back to the user cache for rebuilt user units only.

---

## 10. Risks and open choices

- **Hash algorithm/dependency:** reuse an existing deterministic hash in `compiler/src` (e.g., SHA-256 in `std/hash` is Craft, not compiler C; add a small C SHA-256 or use the existing iface hash code). Keep it fixed in the spec.
- **Source paths inside interfaces:** if interfaces retain absolute paths, key must include project root or paths must be normalized; decide during implementation and test relocation.
- **Cache poisoning:** cache entries are user-owned; validate format/key/source hashes on read. Never execute data from cache beyond parsing with existing `sci_read` checks.
- **Performance:** hashing source/import closure adds cost proportional to source size; cache hashes per unit and reuses dependency hashes from loaded interfaces.
- **Default cache on read-only HOME:** fallback to `--build-dir`/memory and emit a one-time note only when `--verbose`/report is requested.
