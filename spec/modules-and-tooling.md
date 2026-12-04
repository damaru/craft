# SafeC Modules, Standard Library Overview, Diagnostics, and Tooling

Date: 2026-12-04. Status: **normative draft**, synchronized with `spec/language.md` and `spec/rules.md`.

Related: `spec/language.md` (§1.4, §3.3, §6.6, §15, Annex A, Annex C), `spec/rules.md` (§I.5).

---

## 1. File-based modules and `use` aliasing

Each `.sc` file is a module:

- **Namespaced import:** `use io = include("std/io.sc");` brings the `pub` items of `std/io.sc` into scope under the qualifier `io` (`io.println(...)`).
- **Include-once deduplication:** importing the same canonical file path multiple times in one translation unit evaluates and loads it once.
- **Cycles:** cyclic `include` of type or value definitions is a compile-time error naming the cycle.
- **Private by default:** only items marked `pub` (§6.6) are visible through a `use` binding.

---

## 2. Core `libsafec` standard library modules

| Module | Contents |
|---|---|
| `std/mem` | `Arena`, `Rc(T)`, `Arc(T)`, `swap`, `unbox` (`spec/memory.md`) |
| `std/vec` | `Vec(T)` growable array (`Index`/`IndexRef`/`IndexMut`/`IndexSet`) |
| `std/map` | `Map(K, V)` hashtable (`Index`/`IndexRef`/`IndexMut`/`IndexSet`) |
| `std/utf8` | UTF-8 validation and `char` decoding over `str` (`spec/memory.md` §4) |
| `std/io` | `read_file`, `write_file`, `println`, `eprintln` |
| `std/json` | `Dyn`-backed `json.parse`, `json.stringify`, and `fn @json` literal macro (`spec/dyn.md`) |
| `std/sync` | `Mutex(T)`, `RwLock(T)`, `Atomic(T)`, `Channel(T)` (`spec/concurrency.md` §5) |
| `std/test` | `test "name" { ... }` runner and assertions |

---

## 3. Diagnostic code ranges and `--json` output (§15.1)

Stable error-code groups:
- `E001`–`E099`: ownership, borrows, lifetimes, `free`, arenas (`spec/borrow-checker.md`)
- `E100`–`E199`: lexical and syntax errors
- `E200`–`E299`: name resolution, visibility, module/include cycles
- `E300`–`E399`: type checking, HM inference, operator/method resolution (`spec/type-inference.md`)
- `E400`–`E499`: `unsafe` boundaries and C FFI
- `E500`–`E599`: laws, contracts, satisfactions, proofs, and gate failures (`spec/rules.md`)

`safec --json` emits one JSON object per diagnostic (NDJSON):
`{ "code": "E001", "severity": "error", "message": "...", "span": { "file": "...", "line": 1, "col": 1 }, "notes": [...], "fix": null }`

---

## 4. C99 `#line` debugging directives

By default, C99 lowering (§2.2 step 8) emits `#line N "file.sc"` directives so `gdb`, `lldb`, and C compiler diagnostics map directly back to `.sc` source lines. Pass `--no-line-directives` to omit them.