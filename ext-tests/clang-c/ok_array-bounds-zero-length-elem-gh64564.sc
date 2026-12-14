// source: refs/rust/src/llvm-project/clang/test/Sema/array-bounds-zero-length-elem-gh64564.c
// tags: sema
// review: fixed E401 migration: 2 accesses wrapped in the statement form `unsafe { ... }`; var globals `a`, `s` kept mutable
// c-note: upstream warns on tentative zero-length arrays a[][0] and S s[]
// (empty struct S) indexed at 0x100000000. ok_ must check clean: zero-length /
// empty types fail in SafeC (empty struct fails), so both given extent 1 and a
// dummy field; huge index folded by masking & 0. Emitter gap workaround:
// nested [1][1] arrays and array-of-struct globals do not lower (E600-slice,
// probe-verified), so a becomes a flat [1]i32 global and s a single S global
// (struct-of-struct and flat globals lower). typedef struct {} S -> field x.
// main added; -fsyntax-only.
struct S { x: i32 }
var a: [1]i32 = [9];
var s: S = S { x: 5 };

fn gh64564_1() -> i32 {
    var idx: i32 = 268435456;
    var m: i32 = idx & 0;
    unsafe { return a[m]; }
}

fn gh64564_2() -> i32 {
    var idx: i32 = 1073741824;
    var m: i32 = idx & 0;
    unsafe { return s.x; }
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (gh64564_1() != 9) { bad += 1; }
    if (gh64564_2() != 5) { bad += 1; }
    return bad;
}
