# Chapter 12. Unsafe Code, C Interop, and Dynamic Files

Craft isolates unchecked low-level operations inside explicit `unsafe` blocks so audits focus on small, well-defined boundaries, keeps C99 interop direct without wrapper generators, and offers `Dyn` plus per-file `pragma(dynamic);` for dynamic data and host embedding.

## 12.1 `unsafe`, Raw Pointers, `volatile`, and `var` Globals

Craft's `unsafe` does **not** disable the type checker or the borrow checker. Instead, it grants exactly seven extra capabilities (using any of them outside `unsafe` is **E400**, or **E401** for `var` globals):

1. Dereferencing raw pointers (`*p`, `p[i]`) and performing raw pointer arithmetic (`ptr(T)`, `ptr const T`).
2. Calling an `unsafe fn` or any foreign `extern "C"` function.
3. Reading fields of an untagged C `union`.
4. Reading, writing, or borrowing a top-level `var` global (**E401**).
5. Calling `volatile_read` / `volatile_write` for memory-mapped I/O.
6. Using `goto` (**E403** still forbids jumping into or backward over an owner or `defer`).
7. Using `std/setjmp` (`setjmp` / `longjmp`, still checked by **E407**).

Here is memory-mapped I/O combined with a mutable global (`book/examples/ch-12/unsafe_mmio.craft`):

```craft
var COUNTER: u32 = 0;

fn mmio_bump(reg: ptr u32) -> u32 {
    unsafe {
        const cur = volatile_read(reg);
        volatile_write(reg, cur + 1);
        COUNTER += 1;
        return cur + 1;
    }
}

fn main() -> i32 {
    var cell: [1]u32 = [41];
    const p: ptr u32 = raw_ptr(cell);
    return mmio_bump(p) as i32;
}
```

Important raw-pointer rules:

- **`raw_ptr(place)`:** prelude builtin returning a raw pointer to the first element of an array, slice, or `str` place (applying it to a non-place rvalue is **E306**). Forming a raw pointer is safe; dereferencing it requires `unsafe`.
- **No auto-deref on raw pointers (E200):** writing `p.field` or `p.method()` on a `ptr(T)` is error **E200**; write `(*p).field` explicitly inside `unsafe` so raw dereferences are never hidden.
- **`ptr const T` (E003, E315):** writing through `ptr const T` is **E003** even inside `unsafe`, and `const(T)` is valid only as a raw-pointer pointee (**E315**).
- **Drops still run:** `own(T)` and `Drop` destructors declared inside an `unsafe` block still run deterministically on scope exit. `ptr(T)` itself is `Copy`, `Zeroable` (`null`), non-`Send`, non-`Sync`, and carries no drop semantics.
- **Wrapping `unsafe` cleanly:** expose a safe function (`mmio_bump` or a safe wrapper type) with a minimal `unsafe { ... }` block inside, rather than marking entire call trees `unsafe fn`.

## 12.2 C Interop (`cinclude`, `extern "C"`, Exports)

Because Craft lowers directly to C99, calling C libraries and exporting C APIs requires no FFI bridge or code generator (`book/examples/ch-12/c_ffi.craft`):

```craft
cinclude(stdlib.h);

extern "C" {
    fn abs(x: c_int) -> c_int;
}

pub extern "C" fn craft_add(a: c_int, b: c_int) -> c_int {
    return a + b;
}

fn main() -> i32 {
    var r: c_int = 0;
    unsafe {
        r = abs(-42 as c_int);
    }
    return craft_add(r, 0) as i32;
}
```

- **`cinclude(header.h)`:** parses C99 declarations and typed constants from a C header into foreign items and emits `#include <header.h>` in the generated C. Use `use c = cinclude(stdlib.h);` to namespace C symbols that collide with Craft prelude names (such as `c.free`).
- **`extern "C" { ... }`:** declares hand-written foreign prototypes and opaque foreign types (`type FILE;`). Incompatible redeclarations are rejected with **E402**.
- **Exporting to C:** `pub extern "C" fn name(...)` emits an unmangled C function callable from C code (exporting a C keyword, reserved identifier, or `sc_`-prefixed name is **E402**).
- **C-ABI types:** use `c_char`, `c_int`, `c_long`, `c_ssize`, and `usize` (`size_t`) for C signatures, `CStr(a)` / `CString` (`std/str`) for NUL-terminated strings, and `errno()` / `set_errno(v)` (`std/error`) for C `errno`. Flat C-ABI structs (containing no slices, `str`, `[0]T`, or payload enums) pass and return by value identically to C.

## 12.3 `Dyn` and Dynamic Files (`pragma(dynamic);`)

`Dyn` (`spec/dyn.md`) is a `Copy`, GC-backed dynamic value holding inline primitives (`Null`, `Bool`, `Int`, `Float`, `Str`) and GC heap objects (`List`, `Map`, `Fn`, `Host`).

- **Library home & GC binding:** `Dyn`, `IntoDyn`, `FromDyn`, `DynErr`, `DynList`, `DynMap`, and `HostObj` live in `std/dyn`. Using `Dyn` or a dynamic file requires a GC binding (`--gc-binding=...`); otherwise the compiler reports **E214** at the use.
- **Static files with `Dyn`:** conversions are explicit:
  - `Dyn.from(x)` converts any type satisfying `IntoDyn` (`bool`, `i64`, `f64`, `str(static)`, plus any user struct/enum with `derive.derive_dyn(T)`; other types are **E505**).
  - `FromDyn.from_dyn(d)` returns `Result(T, DynErr)`, and accessors like `d.as_i64()` extract concrete values.
  - `std/json` provides `json.parse(bytes) -> Result(Dyn, JsonErr)`, `json.stringify(d) -> String`, and the compile-time `json.lit(r#"..."#)` literal macro.
- **Dynamic files (`pragma(dynamic);`):** placing `pragma(dynamic);` as the **very first item** of a file (**E205** if placed later) opts that file into dynamic defaults: unannotated parameters/bindings default to `Dyn`, literals auto-box, `list[...]` and `map{...}` literals are enabled, and operators/indexing/truthiness dispatch dynamically (`book/examples/ch-12/dynamic_script.craft`):

```craft
pragma(dynamic);

use io = include(std/io.craft);
use json = include(std/json.craft);
include(std/dyn.craft);
include(std/str.craft);

fn bonus(item, extra) {
    return item["score"] + extra;
}

fn main() -> i32 {
    const items = list[
        map{ "name": "a", "score": 10 },
        map{ "name": "b", "score": 25 },
    ];
    var total: i64 = 0;
    for item in items {
        total += bonus(item, 5).as_i64();
    }
    const summary = map{ "total": total, "ok": true };
    io.println(json.stringify(summary).as_str());
    return 0;
}
```

- **Gradual typing:** explicit annotations (`var total: i64 = 0;`) stay unboxed, native Craft even inside a `pragma(dynamic);` file, so hot loops pay zero dynamic overhead.
- **Embedding in C hosts:** C applications embed Craft dynamic scripts through `<craft_dyn.h>` (`sc_vm_new`, `sc_dyn_host`, `sc_vm_call`), catching script traps cleanly at the host boundary without terminating the host process.

## 12.4 Exercises

1. In `c_ffi.craft`, switch `cinclude(stdlib.h);` to `use c = cinclude(stdlib.h);` and call `c.abs(-42 as c_int)` inside `unsafe`.
2. In `unsafe_mmio.craft`, remove the `unsafe { ... }` wrapper from `mmio_bump` and note which error codes are reported (**E400** vs **E401**).
3. In `dynamic_script.craft`, add a `"count": items.len` field to `summary` and print the resulting JSON.
4. Why does Craft require explicit `(*p).field` instead of auto-dereferencing `p.field` on raw pointers (`ptr(T)`)?

---
[← Chapter 11. Structured Concurrency](ch11-concurrency.md) | [Index](index.md) | [Next: Appendix A. CLI, Building, and Tooling →](appendix-a-cli-and-tooling.md)
