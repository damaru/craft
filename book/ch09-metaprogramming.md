# Chapter 9. Compile-Time Execution and Metaprogramming

Craft has **no C preprocessor**: `#define`, `#ifdef`, `#include`, and token-pasting `##` are syntax errors (**E110**). Conditional compilation, compile-time constants, reflection, derives, and hygienic syntax generation are all handled by one mechanism — typed Craft code executed by the compiler's interpreter during Step 3 under a deterministic fuel budget (`--fuel`, overflow is **E600**).

## 9.1 `const` Evaluation and `when`

Top-level `const` bindings are evaluated at compile time using the exact same two's-complement integer semantics as runtime code. Floating-point values are disallowed in compile-time execution (**E603**) so builds are bit-for-bit reproducible across host machines.

Conditional compilation uses `when (cond) { ... } else { ... }` at item, statement, or expression level (`book/examples/ch-09/when_config.craft`):

```craft
const DEBUG: bool = true;

when (DEBUG) {
    const LOG_LEVEL: i32 = 2;
} else {
    const LOG_LEVEL: i32 = 0;
}

fn main() -> i32 {
    when (LOG_LEVEL > 0) {
        return LOG_LEVEL;
    } else {
        return 0;
    }
}
```

Key differences between `when` and `if`:

- **Compile-time `bool` condition (E602):** `cond` must evaluate to a compile-time `bool` (commonly built from `std/target` constants such as `target.OS`, `target.PTR_BITS`, `target.DEBUG`, or `target.HAS_GC`).
- **Untaken branches are tokens only:** the untaken branch is scanned only as a balanced token tree (**E104** if unbalanced) and is **never** type-checked. Code that uses platform-specific C headers or GC-only types can live safely inside a `when (target.HAS_GC) { ... }` branch without triggering errors on targets that lack them.
- **No inner lexical scope:** unlike `if`, a `when` block at item or statement level introduces no scope boundary — `LOG_LEVEL` declared inside `when (DEBUG)` is visible throughout the file.
- **Conditional imports:** an item-level `when` branch may contain `include`, `cinclude`, and `use` imports. Only the selected branch is resolved, so a missing module or C header in an untaken branch is harmless:

```craft
use target = include(std/target.craft);

when (target.OS == target.Os.Linux) {
    use stdio = cinclude(./stdio.h);
    const user: str = "root";
} else when (target.OS == target.Os.Windows) {
    use conio = cinclude(./conio.h);
    const user: str = "Administrator";
}
```

Mutually exclusive branches may declare the same name (as `user` does here), and the selected declaration is visible after the `when`; code that calls a branch-specific name such as `stdio.printf` must itself live in that branch or use a shared wrapper.

## 9.2 Compile-Time Functions (`macro` and `comptime fn`) and `quote`

Craft has one compile-time function mechanism with two declaration heads:

- **`macro name(...) -> R { ... }`** — the ordinary spelling for an expansion whose call is replaced by its result (returning syntax like `expr`/`stmt`/`decl`/`token`, a `type`, or a plain compile-time value like `i32`/`str`).
- **`comptime fn name(...) -> R { ... }`** — the canonical head (used for compiler-provided intrinsics without bodies, canonical proof defs, or general compile-time helpers).

Both are invoked as ordinary calls `name(...)` with no sigil at the call site, and one name cannot be both a runtime function and a compile-time function in the same scope (**E210**). The old `fn @name(...)` spelling is not accepted: `@` is rejected by the lexer; write `macro` or `comptime fn`.

Here is a hygienic logging macro (`book/examples/ch-09/hygienic_macro.craft`):

```craft
unsafe fn print_i32(x: i32) -> void;

macro log_int(x: token) -> stmt {
    return quote {
        {
            const v: i32 = $x;
            unsafe { print_i32(v); }
        }
    };
}

fn main() -> i32 {
    const base: i32 = 40;
    log_int(base + 2);
    return 0;
}
```

### Rules Governing `macro` and `comptime fn`

- **No `prop` return on `macro` (E112):** a proof def is checked and erased, not expanded, so `macro f(...) -> prop` is rejected in favour of `theorem` (Chapter 10).
- **Bodies required on `macro` (E116):** body-less intrinsic declarations (`comptime fn f(...) -> R;`) are legal only inside compiler-provided units (`prelude/*`, `std/meta`, `std/target`, `std/setjmp`).
- **Variadic rest parameters (`...C`):** compile-time functions and macros may end with a rest parameter (`args: ...expr`), which powers `io.println(a, b, ...)` and `meta.concat(...)`. Rest parameters are forbidden on runtime functions, closures, or non-final positions (**E117**).
- **Compile-time-only types (E608):** `type`, `token` (and its refinements `expr`, `stmt`, `decl`, `ident`), and `prop` exist only at compile time; storing one in a runtime local, parameter, or struct field is **E608**.

### Syntax Parameters, `quote`, and Hygiene

- **Unevaluated syntax parameters:** parameters typed `token`, `expr`, `stmt`, `decl`, `type`, or `ident` receive caller syntax unevaluated. Call `eval(e)` (or `meta.eval`) inside the body when you need a compile-time value (non-constant expressions fail with **E511**; excessive nesting with **E616**).
- **Splicing (`$x`):** inside `quote { ... }`, `$name` splices a parameter or compile-time `const` into the generated syntax (`$` outside `quote` is **E103**; splicing an unknown or non-`const` name is **E604**; category mismatch is **E605**/**E310**). Output size is bounded by `--ct-nodes` (**E617**).
- **Name hygiene:** identifiers written directly inside `quote { ... }` resolve in the **macro's definition scope**. The `const v` inside `log_int` never collides with a caller's variable named `v`.
- **Unsafe hygiene:** safety context is hygienic too. The `unsafe { print_i32(v); }` block inside `log_int` grants `unsafe` permission **only** to tokens written by the macro author. Spliced caller tokens `$x` retain the **call site's** safety context — so `log_int(*raw_ptr)` is still rejected with **E400** unless the caller itself is inside `unsafe`.

## 9.3 Type-Level Computation (`pragma(comptime_type_args)`)

Array lengths and compile-time type arguments accept pure runtime `fn` calls by default (e.g., `[align_up(N, 16)]u8`). Allowing a specific type constructor to accept `comptime fn` calls in its type arguments requires `pragma(comptime_type_args)` on that constructor and is recorded in the build/proof report. Cycles between expansion and type checking are rejected with **E606**.

## 9.4 Reflection, Sandboxed `embed`, and Derives (`std/meta`, `std/derive`)

`std/meta` provides compile-time reflection, static assertions, call-site diagnostics, and file embedding; `std/derive` builds code generators on top of `std/meta` (`book/examples/ch-09/std_meta.craft`):

```craft
use meta = include(std/meta.craft);
use derive = include(std/derive.craft);

struct Header {
    magic: u32,
    len: u32,
    flags: u16,
    kind: u8,
}

meta.static_assert(sizeof(Header) <= 16, "Header grew past 16 bytes");

derive.derive_eq(Header);

comptime fn field_count(T: type) -> usize {
    return meta.fields_of(T).len;
}

const N: usize = field_count(Header);

comptime fn must(cond: expr) -> stmt {
    const msg = meta.concat(
        "check failed: ", meta.text_of(cond),
        " (line ", meta.to_text(line()), ", column ", meta.to_text(meta.column()), ")"
    );
    return quote {
        if !($cond) {
            trap($msg);
        }
    };
}

fn main() -> i32 {
    const a = Header { magic: 7, len: 4, flags: 0, kind: 1 };
    const b = Header { magic: 7, len: 4, flags: 0, kind: 1 };
    must(a == b);
    must(N == 4);
    return 0;
}
```

Key facilities in `std/meta` (`spec/lib/meta.md`):

- **Type reflection (E607 on wrong kind):** `meta.kind_of(T)`, `meta.type_name(T)`, `meta.offset_of(T, field)`, `meta.fields_of(T)`, `meta.variants_of(T)`, `meta.params_of(T)`, and `meta.uses_param(T, P)` inspect declarations already declared above the call. `sizeof(T)` and `alignof(T)` are built-in language forms, not `meta` functions.
- **Compile-time errors and assertions:** `meta.static_assert(cond, msg)` expands to `when (!cond) { error(msg) }`, stopping compilation with **E601**. The prelude `error("msg")` replaces C's `#error`.
- **Call-site text and source location:** `meta.text_of(e)` returns the source text of an argument; `meta.column()` joins the prelude `file()` and `line()`, all anchored to the outermost call site in runtime code.
- **Strings, identifiers, and parsing:** `meta.concat(...)`, `meta.to_text`, `meta.to_hex`, `meta.bytes`, `meta.from_bytes`, `meta.ident`, `meta.parse` (**E614** on malformed text), and token walkers (`token_kind`, `children`, `ident_text`, `literal_text`).
- **Sandboxed file embedding:** `meta.embed("rel/path.bin")` returns `[N]u8` and `meta.embed_str("rel/path.txt")` returns `str(static)`. Files are searched only under the calling unit's directory, `-I` directories, and explicit `--embed-allow=DIR` roots, up to `--embed-max` bytes (default 16 MiB) (**E610**–**E613**). Each embedded file's SHA-256 hash is recorded in the unit's `.crafti` interface so modifying the file triggers recompilation automatically.

## 9.5 Exercises

1. Write a `macro assert_eq_i32(a: expr, b: expr) -> stmt` that evaluates both operands **once** (no C-macro double-evaluation bug!) and traps with a message naming both expressions if they differ.
2. Explain why `log_int(*p)` fails to compile in safe code even though `log_int`'s `quote` contains an `unsafe { ... }` block.
3. Add a `when (target.PTR_BITS == 64)` block using `use target = include(std/target.craft);` that defines a `const WORD_BYTES: usize` for 32-bit and 64-bit targets.
4. Use `meta.fields_of(Header)` in `std_meta.craft` to write a `comptime fn has_field(T: type, name: str) -> bool` helper and test it with `meta.static_assert`.

---
[← Chapter 8. Generics, Protocols, and Trait Objects](ch08-generics-and-traits.md) | [Index](index.md) | [Next: Chapter 10. Laws, Contracts, and Proofs →](ch10-laws-and-proofs.md)
