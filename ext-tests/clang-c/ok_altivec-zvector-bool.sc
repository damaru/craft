// source: refs/rust/src/llvm-project/clang/test/Parser/altivec-zvector-bool.c
// tags: parser altivec
// review: fixed E401 migration: 8 accesses wrapped in the statement form `unsafe { ... }`; var globals `bc`, `bsh`, `bshi`, ... (+5 more) kept mutable
// c-note: expected-no-diagnostics. `__vector bool char` etc. are Altivec bool
// vectors; SafeC has no vector types, so each declaration collapses to a
// scalar of its element type (char -> c_char, short / short int -> c_short,
// int -> i32). In C `bool` and `_Bool` name the same type, so the second block
// redeclares the same four objects; SafeC has no tentative redeclaration of a
// global, so the second block uses distinct names (suffix _b). main is added
// for the run-mode area.
var bc: c_char = 0;
var bsh: c_short = 0;
var bshi: c_short = 0;
var bi: i32 = 0;
var bc_b: c_char = 0;
var bsh_b: c_short = 0;
var bshi_b: c_short = 0;
var bi_b: i32 = 0;

fn main() -> i32 {
    unsafe { bc = 1; }
    unsafe { bsh = 1; }
    unsafe { bshi = 1; }
    unsafe { bi = 1; }
    unsafe { bc_b = 1; }
    unsafe { bsh_b = 1; }
    unsafe { bshi_b = 1; }
    unsafe { bi_b = 1; }
    return 0;
}
