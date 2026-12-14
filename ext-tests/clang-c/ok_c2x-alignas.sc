// source: refs/rust/src/llvm-project/clang/test/Parser/c2x-alignas.c
// tags: parser c2x
// review: fixed file-scope values changed `var` -> `const` so the reads no
// longer need `unsafe` (ISS-173 now gates a `var`-global read)
// c-note: upstream is a -verify matrix of _Alignas/alignas interleaved with
// __attribute__(()) and [[]] in global, member and local declarations, with
// expected-warning ("attribute ignored") and expected-error ("an attribute
// list cannot appear here") cases. SafeC has no _Alignas, no __attribute__
// and no [[]] attributes, so every attribute is dropped and each declaration
// is kept in well-formed shape: the forward-declared `struct c1` (warning
// only) becomes a struct with a dummy i32 field (empty structs fail);
// globals a-e become plain i32 globals; struct C1's five members become
// plain i32 fields a-e; fn_with_decl's five locals become plain i32 locals.
// The expected-error shapes (attribute after attribute) are normalised to
// the same plain declaration, which is the well-formed member of each row.
// main is added (C test has none) and checks the C1 shape.
struct c1 {
    dummy: i32
}

const a: i32 = 0;
const b: i32 = 0;
const c: i32 = 0;
const d: i32 = 0;
const e: i32 = 0;

struct C1 {
    a: i32,
    b: i32,
    c: i32,
    d: i32,
    e: i32
}

fn fn_with_decl() -> i32 {
    var a2: i32 = 1;
    var b2: i32 = 2;
    var c2: i32 = 3;
    var d2: i32 = 4;
    var e2: i32 = 5;
    return a2 + b2 + c2 + d2 + e2;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var v: C1 = C1 { a: 1, b: 2, c: 3, d: 4, e: 5 };
    var w: c1 = c1 { dummy: 9 };
    if (v.a + v.b + v.c + v.d + v.e != 15) { bad += 1; }
    if (w.dummy != 9) { bad += 1; }
    if (fn_with_decl() != 15) { bad += 1; }
    if (a + b + c + d + e != 0) { bad += 1; }
    return bad;
}
