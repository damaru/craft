# Chapter 12. Unsafe Code, C Interop, and Dynamic Files

SafeC isolates unchecked low-level operations inside explicit `unsafe` blocks while keeping C99 interop direct, and provides `Dyn` plus per-file `pragma(dynamic);` for dynamic data and host embedding.

## 12.1 `unsafe`, Raw Pointers, `volatile`, and `var` Globals

Inside `unsafe { ... }` (or an `unsafe fn`), a program may dereference `ptr(T)` / `ptr const T`, perform pointer arithmetic, call foreign C functions, read untagged `union` fields, use `goto`, call `volatile_read`/`volatile_write`, or access top-level `var` globals (`book/examples/ch-12/unsafe_mmio.sc`):

```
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
    var cell: u32 = 41;
    const p: ptr u32 = raw_ptr(^cell);
    return mmio_bump(p) as i32;
}
```

Automatic scope-end drops (`own(T)` and `Drop`) **still run** for owners declared inside `unsafe`. `ptr(T)` is `Copy`, nullable (`null`), and carries no drop semantics.

## 12.2 C Interop (`cinclude`, `extern "C"`, Exports)

SafeC calls C directly without wrapper generators (`book/examples/ch-12/c_ffi.sc`):

```
cinclude(stdlib.h);

extern "C" {
    fn abs(x: c_int) -> c_int;
}

pub extern "C" fn safec_add(a: c_int, b: c_int) -> c_int {
    return a + b;
}

fn main() -> i32 {
    var r: c_int = 0;
    unsafe {
        r = abs(-42 as c_int);
    }
    return safec_add(r, 0) as i32;
}
```

- `cinclude(header.h)` translates C99 declarations and typed constants into foreign items; `extern "C" { ... }` declares hand-written prototypes and opaque foreign types (`type FILE;`).
- Use C-ABI integer aliases (`c_char`, `c_int`, `c_long`, `c_ssize`, `usize` for `size_t`) and `CStr` (`spec/memory.md` §4a) at FFI boundaries. C-ABI-compatible structs (no slices, `str`, `[0]T`, or payload enums) pass and return by value.
- `pub extern "C" fn` exports a SafeC function with unmangled C linkage for C callers.

## 12.3 `Dyn` and Dynamic Files (`pragma(dynamic);`)

`Dyn` (`spec/dyn.md`) is a `Copy`, GC-backed value type holding inline primitives (`Null`, `Bool`, `Int`, `Float`, `Str`) and GC heap objects (`List`, `Map`, `Fn`, `Host`).

- **In static files:** `Dyn` requires explicit `Dyn.from(x)` / `d.as_i64()` conversions (and `json.lit` compiles a JSON string, usually a raw string, to explicit `Dyn` calls).
- **In dynamic files:** placing `pragma(dynamic);` as the first item of a file opts that file into untyped `Dyn` defaults, implicit boxing, `list[...]` / `map{...}` literals, dynamic operators/truthiness, and dynamic method dispatch (`book/examples/ch-12/dynamic_script.sc`):

```
pragma(dynamic);

use io = include("std/io.sc");
use json = include("std/json.sc");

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

Explicit annotations (`var total: i64 = 0;`) stay unboxed native SafeC even inside a dynamic file. C hosts embed SafeC scripts through `<safec_dyn.h>` (`sc_vm_new`, `sc_dyn_host`, `sc_vm_call`), where script traps are caught cleanly at the host boundary.