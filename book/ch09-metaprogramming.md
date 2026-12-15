# Chapter 9. Compile-Time Execution and Metaprogramming

SafeC has no C preprocessor (`#define`, `#ifdef`, `#include`). Conditional compilation, constant evaluation, and syntax generation are handled by typed compile-time code executed by the compiler's interpreter under a deterministic fuel budget.

## 9.1 `const` Evaluation and `when`

Top-level `const` bindings are evaluated at compile time using the same two's-complement integer semantics as runtime code. Conditional compilation uses `when (cond) { ... } else { ... }` at item, statement, or expression level (`book/examples/ch-09/when_config.sc`):

```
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

- Untaken `when` branches are read only as balanced token trees and need not type-check on the current target.
- Unlike `if`, a `when` block at item or statement level introduces no inner lexical scope — `LOG_LEVEL` is visible throughout the file.

## 9.2 Compile-Time Functions (`comptime fn`, `macro`) and `quote`

There is one mechanism — a compile-time function run by the compiler's interpreter — with two heads for writing an expansion. The canonical head is `comptime fn name(...) -> R`; the ordinary spelling for a function whose call is replaced by its result is `macro name(...) -> R`. Both are called as `name(...)` (with no marker at the call site), and a name cannot be both a runtime function and a compile-time function in the same scope. The `hygienic_macro` example uses the `macro` head (`book/examples/ch-09/hygienic_macro.sc`):
```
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

The same declaration with the canonical head, `comptime fn log_int(x: token) -> stmt { ... }`, is the identical function: `judge`, the checker and `spec/rules.md` never see which head you wrote.

**Which head when?** Write `macro` for an expansion: returning syntax (`token` and its refinements such as `expr`/`stmt`/`decl`), a `type`, or a plain compile-time value (`i32`, `str`, `[]u8`, ...) whose call is replaced by the result. Write `comptime fn` when you want the canonical form — an intrinsic declaration in a compiler-provided unit, or a result that varies. Two rules guard the short head:

- **`macro` may not return `prop` (E112).** A proof def is not an expansion — the checker consumes it and nothing is replaced — so `macro f(...) -> prop` is rejected and the diagnostic names `theorem` (Chapter 10). `comptime fn f(...) -> prop` stays legal as the canonical proof-def form, paired with its `law`/`theorem` line.
- **A `macro` must have a body (E116).** `macro f(...) -> R;` would be an intrinsic declaration, and intrinsics are canonical-only: write `comptime fn f(...) -> R;` in a compiler-provided unit. (Rest parameters — the variadic `...C` form, as in `io.println` — are allowed in both heads; E117 elsewhere.)

The old spelling `fn @name(...)` is still accepted as a deprecated alias of `comptime fn name(...)` during the migration window, with no warning; new code writes `macro` or `comptime fn`.

The hygiene material below is shown on the `log_int` example — read `comptime fn` there as either head:

- **Unevaluated syntax parameters:** parameters typed `token`, `expr`, `stmt`, `decl`, `type`, or `ident` receive syntax unevaluated. Call `eval(e)` inside a compile-time function body when a compile-time value is needed.
- **Name hygiene:** identifiers written inside `quote { ... }` resolve at the macro's definition site; `const v` above cannot collide with a caller's `v`. `$x` splices a parameter or compile-time `const` into the quote.
- **Unsafe hygiene (Q58):** safety context is hygienic too. The `unsafe` block inside `log_int` covers only tokens written by the quote (`print_i32(v)`). Spliced caller tokens `$x` keep the **call site's** safety context, so `log_int(*raw_ptr)` is still rejected unless the call site itself is inside `unsafe`.

## 9.3 Type-Level Computation (`pragma(comptime_type_args)`)

Array lengths and type arguments accept pure runtime `fn` calls by default (`[size_for(N)]u8`). Opting a specific type constructor into `comptime fn` calls requires `pragma(comptime_type_args)` on that constructor and is recorded in the proof report.

## 9.4 The `std/meta` and `std/derive` Libraries

Compile-time code that needs to look at types, at the build, or at its own call site uses `std/meta` (`spec/lib/meta.md`); the code generators for the routine requirements are in `std/derive` (`book/examples/ch-09/std_meta.sc`):

```
use meta = include(std/meta.sc);
use derive = include(std/derive.sc);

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

- **Reflection:** `meta.kind_of(T)`, `meta.type_name(T)`, `meta.offset_of(T, field)`, `meta.fields_of(T)`, `meta.variants_of(T)` and `meta.params_of(T)` describe a declaration. They run when the call is expanded, so the type must already be declared above the call. `sizeof(T)` and `alignof(T)` are language forms, not `meta` functions.
- **Assertions:** `meta.static_assert(cond, msg)` is sugar for `when (!cond) { error(msg) }`; a failing one stops compilation with E601. There is no `compile_error`; the prelude `error("msg")` does that job.
- **Call-site text and position:** `meta.text_of(e)` gives the source text of an argument, `meta.column()` joins the prelude `file()` and `line()`; all denote the position of the outermost call in run-time code. This is what `must` uses to write a trap message that names the failing condition. `trap(msg)` takes a `str` of any lifetime, so the message may also be built at run time.
- **Strings and names:** `meta.concat(...)` (any number of parts), `meta.to_text`, `meta.to_hex`, `meta.bytes`, `meta.from_bytes` and `meta.ident` build compile-time text and spliceable names. `meta.embed("path")` and `meta.embed_str("path")` read a file at compile time inside a sandbox of the source directory and the `-I` directories.
- **Derives:** `derive.derive_eq(T)` writes `PartialEq` and `Eq` (the `Eq` laws are proved for plain-data types), `derive.derive_ord(T)` writes `PartialOrd` and `Ord` (after `derive_eq`), `derive.derive_hash(T)` writes the streaming `Hash` of `std/hash`, and `derive.derive_format(T)` and `derive.derive_dyn(T)` write `Format` and the `Dyn` conversions. Each is called after the declaration, in the unit that declares the type.
