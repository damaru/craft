# Proposal: `safec api` — Inspectable Unit Signatures, Capabilities, and Contracts

Status: **Adopted and implemented (2026-12-20)** — `safec api` (human and `--json`) implemented in `compiler/src/driver/cmd_api.c`.
Amends: `spec/modules-and-tooling.md` §3 (`--json`), §5 (command line, `.sci` interfaces).
Source: Pomarlang `pomar api` (`research-docs/pomar.md` §3.1), Go `go doc`.

---

## 1. Problem

Every compiled SafeC unit already produces a `.sci` interface recording:
- all `pub` types, constants, functions, methods, requirements, and satisfactions;
- per-function transitive capability/binding summaries (`alloc`, `gc`, `os`, `fs`, `net`, `time`, `proc`, `c_setjmp`, `c_stdio`, etc., `spec/modules-and-tooling.md` §5);
- all `requires` / `ensures` contracts and `theorem` discharge statuses (`proved`, `proved assuming: ...`, `tested`, `runtime`, `assumed`, `open`).

Today, `--dump-sci` is an internal debug dump. Developers, code reviewers, and LLM/coding agents have no clean, stable CLI command to inspect a module's public surface together with its **static cost, capability, and verification contracts** without reading its implementation.

---

## 2. Design

Add a driver subcommand:

```sh
safec api [OPTIONS] TARGET [SYMBOL]
```

where `TARGET` is a `.sc` file path, a `.sci` interface path, or a bare standard-library module path (e.g., `std/arena.sc`, `std/io.sc`), and optional `SYMBOL` filters output to a single item or `Type.method`.

### 2.1 Human-Readable Output (Default)

Prints normalized public declarations grouped by kind (constants, types, requirements, satisfactions, functions/methods, theorems), annotated with two compact compiler-computed lines per callable:

```safec
// unit: std/io.sc  (tier: 2, target: linux-x86_64)

pub fn read_file(path: str) -> Result(Vec(u8), rw.IoErr);
  // caps: alloc, os(fs)
  // contracts: none

pub fn BufReader(R: type).read(self: ^BufReader(R), dst: ^[]u8) -> Result(usize, rw.IoErr)
    where rw.Reader(R);
  // caps: polymorphic(R)
  // contracts: none

pub fn div_pos(a: u32, b: u32) -> u32
    requires(b != 0)
    ensures((r) => r <= a);
  // caps: pure, noalloc
  // status: tested over sample(10000)

pub theorem count_down_zero(n: u32) -> eq(u32, count_down(n), 0);
  // status: proved
```

### 2.2 Capability Summary Labels

Derived directly from existing `.sci` per-function summaries (zero new analysis passes):

| Label | Meaning |
|---|---|
| `pure` | Satisfies proof/contract purity (`spec/rules.md` C.5: no `unsafe`, FFI, floats, alloc, `mut` writes, `var` globals) |
| `noalloc` | Does not transitively allocate (Tier 1 safe) |
| `alloc` | Transitively calls `libsafec` heap allocator (`box`, `Vec`, `Arena`, etc.) |
| `gc` | Transitively uses `gc(T)` or `Dyn` (`--gc-binding`) |
| `os(...)` | Transitively uses OS binding family (`fs`, `net`, `time`, `proc`, `env`) |
| `thread` / `clock` | Transitively uses thread binding / clock (`scope timeout`, `sleep`) |
| `cap(...)` | Needs target C capability (`c_setjmp`, `c_stdio`, etc.) |
| `unsafe` | Declared `unsafe fn` or `extern "C"` |

### 2.3 Machine-Readable Output (`--json`)

With `--json`, `safec api` writes a single JSON object (or NDJSON with `--ndjson`) to stdout with fixed fields:
- `unit`, `tier`, `target_config_hash`
- `items`: array of `{ kind, name, signature, doc_span, capabilities: [...], contracts: [...], status, assumptions: [...] }`

This gives IDEs, doc generators, CI capability-diff checks (e.g., "fail CI if a Tier 1 function accidentally starts allocating"), and coding agents a zero-ambiguity view of any module.

### 2.4 Options

- `--all` — include private items (useful when auditing a single file).
- `--caps-only` — list each function and its capability summary on one line (grep-friendly).
- `--json` — machine-readable JSON output on stdout.
- `--no-rebuild` — fail with **E404** if `.sci` is stale rather than recompiling.

---

## 3. Implementation & Compatibility

- **Zero language changes:** no new syntax, no runtime impact, no C99 lowering changes.
- **Reads `.sci` directly:** if a `.sci` is up-to-date, `safec api` needs no parsing or type checking at all.
- **Exit status:** follows `spec/modules-and-tooling.md` §3 (`0` ok, `1` compile error / unknown symbol, `2` usage / I/O error).
