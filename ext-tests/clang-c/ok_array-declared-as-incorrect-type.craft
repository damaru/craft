// source: refs/rust/src/llvm-project/clang/test/Sema/array-declared-as-incorrect-type.c
// tags: sema
// review: fixed E401 migration: 6 accesses wrapped in the statement form `unsafe { ... }`; var globals `a1`, `a2_first`, `a2b`, ... (+3 more) kept mutable; earlier review: a stale c-note name ("a5_second" globals do not exist; the note now names a2b/a5b)
// c-note: upstream -verify: compatible redeclarations (a1 int[] -> int[1],
// a3 int[][2] -> int[1][2]) accepted, incompatible redefinitions (a2 float vs
// int, a4 rank change, a5 dimension permutation) are errors. ok_ must check
// clean: keep only compatible definitions (a1, a3 shapes), incompatible second
// shapes under distinct names a2b/a4b/a5b so both shapes exist cleanly.
// Emitter gap workaround: nested-array globals emit non-constant-initializer
// C warnings (build passes but noisy), so a3/a5b are flattened to 1D globals
// [2]i32 / [6]i32 with row-major values; the a2b/a5b elements are used in
// main so no unused warnings. main added; -fsyntax-only.
var a1: [1]i32 = [11];
var a2_first: [1]i32 = [1];
var a2b: [1]f32 = [2.0];
var a3: [2]i32 = [21, 22];
var a4b: [2]i32 = [41, 42];
var a5b: [6]i32 = [51, 52, 53, 54, 55, 56];

fn main() -> i32 {
    var bad: i32 = 0;
    unsafe { if (a1[0] != 11) { bad += 1;  }}
    unsafe { if (a2_first[0] != 1) { bad += 1;  }}
    unsafe { if (a3[1] != 22) { bad += 1;  }}
    unsafe { if (a4b[1] != 42) { bad += 1;  }}
    unsafe { if (a5b[5] != 56) { bad += 1;  }}
    unsafe { if (a2b[0] != 2.0) { bad += 1;  }}
    return bad;
}
