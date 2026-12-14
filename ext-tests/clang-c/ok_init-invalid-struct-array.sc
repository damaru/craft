// source: refs/rust/src/llvm-project/clang/test/Sema/init-invalid-struct-array.c
// tags: sema
// review: fixed struct globals stay var (ISS-181) and are read in statement-form unsafe (ISS-173)
// c-note: upstream is -verify: an unknown field type is an error, and the
// array-of-struct designated initialisers {[0].i = 0, [1].i = 1, {}} should
// not crash. SafeC has no unknown-type fields, so `u` is an i32, and the
// designated array initialiser is written as three struct assignments.
// main is added for the run-mode area.
struct S {
    u: i32,
    i: i32,
}

var s0: S = S { u: 0, i: 0 };
var s1: S = S { u: 0, i: 1 };
var s2: S = S { u: 0, i: 0 };

fn main() -> i32 {
    var r: i32 = 0;
    unsafe { r = s0.i + s1.i + s2.i - 1; }
    return r;
}
