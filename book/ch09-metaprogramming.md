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

## 9.2 Compile-Time Functions (`fn @`) and `quote`

A compile-time function is defined with `fn @name(...) -> R` and called as `name(...)` (with no `@` at the call site). A name cannot be both a runtime function and a compile-time function in the same scope (`book/examples/ch-09/hygienic_macro.sc`):

```
unsafe fn print_i32(x: i32) -> void;

fn @log_int(x: token) -> stmt {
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

- **Unevaluated syntax parameters:** parameters typed `token`, `expr`, `stmt`, `decl`, `type`, or `ident` receive syntax unevaluated. Call `eval(e)` inside `fn @` when a compile-time value is needed.
- **Name hygiene:** identifiers written inside `quote { ... }` resolve at the macro's definition site; `const v` above cannot collide with a caller's `v`. `$x` splices a parameter or compile-time `const` into the quote.
- **Unsafe hygiene (Q58):** safety context is hygienic too. The `unsafe` block inside `log_int` covers only tokens written by the quote (`print_i32(v)`). Spliced caller tokens `$x` keep the **call site's** safety context, so `log_int(*raw_ptr)` is still rejected unless the call site itself is inside `unsafe`.

## 9.3 Type-Level Computation (`pragma(comptime_type_args)`)

Array lengths and type arguments accept pure runtime `fn` calls by default (`[size_for(N)]u8`). Opting a specific type constructor into `fn @` calls requires `pragma(comptime_type_args)` on that constructor and is recorded in the proof report.