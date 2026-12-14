// source: refs/rust/src/llvm-project/clang/test/Parser/c11-noreturn.c
// tags: parser c11
// review: fixed file-scope values changed `var` -> `const` so the reads no
// longer need `unsafe` (ISS-173 now gates a `var`-global read)
// c-note: upstream expects errors for every _Noreturn placement except on a
// function declarator (_Noreturn after the declarator, on variables, in a
// typedef, on params/locals/members). SafeC has no _Noreturn spelling, so
// each case is made well formed: f becomes a plain fn declared in the one
// correct position (two declarations of one fn collapse to one definition);
// the misplaced-position errors become plain declarations keeping the names
// (c1/c2 as i32 globals, g as a plain fn typedef, AlsoBad as a global, S/GH56800
// get dummy i32 fields because empty structs fail, e/f1 become plain i32), and
// func's _Noreturn param (param-assignment is E003, so it is used read-only)
// and the _Noreturn for-loop init become plain i32. main is added.
struct S {
    dummy: i32
}

enum E {
    e
}

struct GH56800 {
    f1: i32
}

const c1: i32 = 0;
const c2: i32 = 0;

const AlsoBad: i32 = 0;

type g_t = (i32) -> i32;

fn f() -> i32 {
    return 5;
}

fn g_stub(v: i32) -> i32 {
    return v;
}

fn func(this_too: i32) -> i32 {
    var total: i32 = this_too;
    var i: i32 = 0;
    while (i < 10) {
        total += i;
        i += 1;
    }
    return total;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var sv: S = S { dummy: 1 };
    var gv: GH56800 = GH56800 { f1: 2 };
    var gf: g_t = g_stub;
    if (f() != 5) { bad += 1; }
    if (gf(3) != 3) { bad += 1; }
    if (func(0) != 45) { bad += 1; }
    if (sv.dummy + gv.f1 != 3) { bad += 1; }
    if ((E.e as i32) != 0) { bad += 1; }
    if (c1 + c2 + AlsoBad != 0) { bad += 1; }
    return bad;
}
