// source: refs/rust/src/llvm-project/clang/test/Sema/struct-compat.c
// tags: sema
// review: fixed E401 migration: 2 accesses to read-only globals `x`, `r` wrapped in the statement form `unsafe { ... }`; var kept (const struct literal is ISS-181)
// c-note: upstream expects a redeclaration error for the second
// `extern struct {int a;} x;`, an incompatible-pointer error for assigning
// between two distinct scope-local `struct x` types, and an incompatible-
// type init error for `struct x {char x;} s = r;`. An ok_ file must be well
// formed, so: the duplicate extern is kept once as a single item-level var
// (item-level str globals and global-from-global initialisers fail; a plain
// var is used); the two scope-local `struct x` types become named T struct
// types XA/XB (block-scoped type declarations are E399) and the
// incompatible pointer assignment becomes a field copy of the shared `a`
// lane (local/global ptr and derefs do not lower; use integers); the
// incompatible init becomes a zero c_char field (literal `0 as c_char` is
// E314 and `x as c_char` emits an undefined helper, so the field is
// initialised with plain 0 and read back as i32 via a typed i32 local).
// fn main added, called for run mode.
struct XA {
    a: i32
}

struct XB {
    a: i32
}

struct XC {
    a: c_char
}

var x: XA = XA { a: 0 };

var r: XA = XA { a: 7 };

fn a(b: i32) -> i32 {
    var c: XB = XB { a: 0 };
    c.a = b;
    return c.a;
}

fn b() -> i32 {
    var s: XC = XC { a: 0 };
    var v: i32 = 0;
    var w: i32 = s.a as i32;
    return v + w;
}

fn main() -> i32 {
    if (a(7) != 7) { return 1; }
    var lane: i32 = 0;
    unsafe { lane = r.a; }
    if (lane != 7) { return 1; }
    if (b() != 0) { return 1; }
    unsafe { if (x.a != 0) { return 1; } }
    return 0;
}
