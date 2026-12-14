// source: refs/rust/src/llvm-project/clang/test/Sema/PowerPC/aix-attr-align.c
// tags: sema powerpc
// review: fixed E401 migration: 5 accesses wrapped in the statement form `unsafe { ... }`; var globals `a`, `b` kept mutable; earlier review: static_baz returned a spurious p1; C computes sp2.b + c + e
// c-note: upstream checks AIX binary-compatibility warnings for 16-byte
// aligned struct members passed by value; only struct S's `b` member warns.
// SafeC has no aligned attributes, so they are dropped and the structs keep
// their members, each `int x[8]` collapsed to one i32 because a struct field of
// array type does not lower. The all-zero global arrays keep their real shape.
// Pointer parameters and arguments become i32 (the pointer is not the point),
// the variadic `vararg_baz` becomes fixed-arity, and static_baz computes
// `sp2.b + c + e` and returns it because C assigns it to the `a` parameter
// (assigning to a parameter is E003). main is added for the run-mode area and
// returns 0.
struct R { b: i32 }

struct S { a: i32, b: i32 }

struct T { a: i32, b: i32 }

var a: [8]i32 = [0, ..];
var b: [4]i32 = [0, ..];

fn baz(p1: i32, p2: i32, c: i32, d: i32, e: i32, f: i32, s: S) -> void {}

fn jaz(p1: i32, p2: i32, c: i32, d: i32, e: i32, f: i32, t: T) -> void {}

fn vararg_baz(p1: i32, p2: i32, c: i32, d: i32, e: i32, f: i32, s: S) -> void {}

fn static_baz(p1: i32, p2: i32, c: i32, d: i32, e: i32, f: i32, sp2: S) -> i32 {
    return sp2.b + c + e;
}

fn foo(p1: i32, p2: i32, p3: i32, p4: i32, p5: i32, p6: i32, p7: i32, p8: i32, s: S, t: T) -> void {
    unsafe { baz(p1, p2, s.b, p3, b[0], p5, s); }
    unsafe { jaz(p1, p2, a[0], p3, s.a, p5, t); }
    unsafe { jaz(p1, p2, s.b, p3, b[0], p5, t); }
    unsafe { vararg_baz(p1, p2, s.b, p3, b[0], p5, s); }
    unsafe { static_baz(p1, p2, s.b, p3, b[0], p5, s); }
}

fn main() -> i32 {
    var s: S = S { a: 0, b: 0 };
    var t: T = T { a: 0, b: 0 };
    foo(1, 2, 3, 4, 5, 6, 7, 8, s, t);
    return 0;
}
