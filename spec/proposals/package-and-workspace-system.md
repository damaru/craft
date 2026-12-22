# Proposal: Package, Workspace, and Dependency System (`craft.toml`)

Status: **Draft proposal** (not adopted).
Amends/relates: `spec/modules-and-tooling.md`, `spec/language.md` §3.3 (imports), `compiler/src/driver/build_plan.c`, `compiler/src/sema/build_order.c`.
Motivation: Craft currently resolves imports strictly by file path (`include("foo.craft")`, `include(std/vec.craft)`) plus CLI `-I` flags. Real multi-module projects need a declarative manifest (`craft.toml`), package-scoped import namespaces, deterministic lockfiles (`craft.lock`), multi-package workspaces, and a unified `craft build` / `craft test` / `craft run` project driver.

---

## 1. Problem

Today, building a non-trivial Craft project requires ad-hoc shell scripts (`build.sh`) passing `--target`, `-I`, `--out-dir`, `--sci-dir`, `--ld-flag`, and `--cc-flag`:

1. **No package namespace:** `include("util.craft")` is relative to the importing file or `-I` search directories; two libraries cannot safely both have a `util.craft` without manual path prefixes.
2. **No dependency resolution or version pinning:** There is no manifest declaring dependencies, minimum versions, C link flags (`-lvulkan`, `-lglfw`), or target bindings (`os`, `thread`, `gc`, `math`).
3. **No workspace build graph:** Multi-binary / multi-library repos must manually coordinate build order and shared `.crafti` / `.o` artifacts.
4. **No reproducible lockfile:** Dependency commits/versions and C system library requirements are not recorded in a deterministic lockfile.

---

## 2. Manifest Format (`craft.toml`)

A package is a directory containing a `craft.toml` manifest:

```toml
[package]
name = "box3d"
version = "0.1.0"
edition = "2026"

[build]
target = "linux-x86_64"      # default target preset (overridable via --target)
backend = "c"                # c | clang | llvm | wasm
out_dir = "build"

[bindings]
os = "posix"
thread = "posix"
gc = "none"

[[bin]]
name = "3dbox"
root = "src/main.craft"

[lib]
name = "box3d"
root = "src/lib.craft"          # optional library entry point

[dependencies]
math3d = { path = "../math3d" }
vk     = { git = "https://example.org/craft-vk.git", rev = "a1b2c3d" }
http   = "0.4"               # registry dependency (Phase 3)

[sys-links]
# Declarative native link flags & pkg-config (replaces manual --ld-flag)
libs = ["vulkan", "glfw", "dl", "m"]
# pkg_config = ["vulkan", "glfw3"]
```

### Workspaces

A workspace root `craft.toml` groups related packages sharing one `build/` cache and one `craft.lock`:

```toml
[workspace]
members = ["libs/syntax", "libs/vm", "examples/3dbox"]
```

---

## 3. Package-Scoped Imports (`spec/language.md` §3.3)

Imports stay backwards-compatible with existing relative paths and `std/`:

- **Standard library:** `use vec = include(std/vec.craft);` (unchanged).
- **Relative unit within the same package:** `use mat = include("math.craft");` (unchanged).
- **Named dependency package:** `use vk = include(vk/vulkan.craft);` or `use vk = include(vk);` (resolves `vk`'s `[lib].root`).
- **Package-root-relative import:** `use cfg = include(pkg/config.craft);` (resolves from the current package's `src/` root, avoiding `../../../` chains).

### Isolation & Mangling
- Each package gets a unique package ID (`pkg_name` + major/minor or hash) fed into the existing `Mangler` (`sc_P<pkg>...U<unit>...`) so two packages with identical file names (`util.craft`) never collide at link time or in `.crafti` directories.
- A package may only import packages explicitly listed in its own `[dependencies]` (no accidental transitive dependency leakage).

---

## 4. Lockfile (`craft.lock`) and Determinism

- `craft.lock` records exact resolved versions, git revisions, content SHA-256 hashes, and dependency edges in deterministic sorted order.
- `craft build --frozen` / `--offline` refuses network access and fails if `craft.lock` is out of date with `craft.toml`.
- Integrates with Craft's existing `iface_config_hash` (`CfgKV`) so changing `[build]` or `[bindings]` in `craft.toml` automatically invalidates stale `.crafti`/`.o` artifacts.

---

## 5. CLI Integration

When invoked without explicit `.craft` file arguments in a directory containing (or beneath) `craft.toml`:
- `craft build [--release] [--bin NAME] [--workspace]` — builds targets using the package graph and `build_plan`.
- `craft test [--workspace] [--filter SUBSTR]` — runs `test` items across packages.
- `craft run [--bin NAME] -- [args...]` — builds and runs a binary target.
- `craft check [--workspace]` — runs full semantic/borrow/proof checks without linking.
- `craft init [--lib|--bin]` — scaffolds a new `craft.toml` + `src/main.craft`.

Explicit file arguments (`craft build main.craft`) continue to work unchanged for standalone scripts and conformance tests.

---

## 6. Staged Delivery

1. **Stage 1 — Local Manifest & Path Dependencies:** Parse `craft.toml` (`[package]`, `[build]`, `[bindings]`, `[bin]`/`[lib]`, `[sys-links]`, `path` deps, `[workspace]`); wire `pkg/` and `<dep>/` import resolution into `sema/build_order.c` and `driver/build_plan.c`.
2. **Stage 2 — Lockfile & Git Dependencies:** Add `craft.lock`, content hashing, `--frozen`/`--offline`, and git dependency fetching into a local cache (`~/.cache/craft/`).
3. **Stage 3 — Package Registry (Optional):** Index/tarball registry resolution with signed checksums and semver solver.
