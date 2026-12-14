// source: refs/rust/src/llvm-project/clang/test/Sema/bpf-attr-preserve-static-offset-warns.c
// tags: sema
// review: fixed E401 migration: 1 read-only global `g` became const; 1 access wrapped in the statement form `unsafe { ... }` (1 of them whole function bodies, where a local initialiser reads the global)
// c-note: upstream expects errors for preserve_static_offset on a typedef,
// a field, a global, functions and parameters, and with an argument.
// SafeC has no attributes, so those forms are dropped for an ok_ test; the
// correct usages stay as types foo/quux/doug (packed dropped), and the
// incorrect-usage declarations become plain declarations keeping their
// shapes: bar as a type, goo with field a, global g, ffunc1/ffunc2/ffunc3,
// buz with field a (the "hello" argument dropped). main added.
type bar = i32;
struct foo { a: i32 }
union quux { a: i32 }
struct doug { a: i32 }
struct goo { a: i32 }
struct buz { a: i32 }
const g: i32 = 7;
fn ffunc1() -> void { }
fn ffunc2(a: i32) -> i32 { return a; }
fn ffunc3() -> i32 {
    var a: i32 = 1;
    return a;
}
fn main() -> i32 {
    unsafe {
        var f: foo = foo { a: 1 };
        var q: quux = quux { a: 2 };
        var d: doug = doug { a: 3 };
        var gg: goo = goo { a: 4 };
        var bz: buz = buz { a: 5 };
        var b: bar = 6;
        var s: i32 = f.a + q.a + d.a + gg.a + bz.a + b + g;
        if (ffunc2(10) != 10) { return 1; }
        if (ffunc3() != 1) { return 2; }
        if (s != 28) { return 3; }
        return 0;
    }
}
