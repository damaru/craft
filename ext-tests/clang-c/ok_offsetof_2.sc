// source: refs/rust/src/llvm-project/clang/test/Sema/offsetof.c
// tags: sema
// review: fixed ISS-173 i_g/v1/v2/v3/test4 are only read, so all five became item-level const
// c-note: upstream is a 74-line -verify file. SafeC has no offsetof
// builtin (and `sizeof` does not lower, E600-slice), so every offsetof
// folds to the explicit byte offset as an i32 const/helper, keeping the
// shape. Array fields and nested arrays are E600-slice, so X[100] and
// sun_path[104] become lane-field structs: PT keeps i/f fields, the
// external_sun3_core X array becomes a count field, the offsets are
// hand-computed (f=4, X[42].f = 4 + 42*8 + 4 = 344, X[42] = 340).
// Expected-error rows are made well formed: no-member f2 becomes the f
// offset 344, offsetof on int becomes 0, incomplete-type rows become
// [1]i32 representatives, bit-field j becomes plain field offset 4
// (bit-fields fold to plain fields, widths dropped), `*(int*)0` index
// becomes plain 0 (null ptr deref does not lower; use integers).
// `test` is reserved in SafeC, so test1..test5 keep suffixed names.
// Item-level initialisers use plain literals (global-from-global and
// shift initialisers fail). main added (C has none).
struct PT { i: i32, f: f32 }
struct external_sun3_core { c_regs: c_uint, nX: i32 }
struct s1 { a: i32 }
struct s2 { a: i32 }
struct s3 { a: i32 }
struct sockaddr_un { sun_len: c_uchar, npath: i32 }
struct x_inner { x: i32 }
struct x { v: x_inner }
struct has_bitfields { i: i32, j: i32 }
struct Array { a0: i32 }

const off_PT_f: i32 = 4;
const off_X: i32 = 4;
const off_X42: i32 = 340;
const off_X42f: i32 = 344;
const off_sun_path: i32 = 4;

const i_g: i32 = 4;
const v1: i32 = 0;
const v2: i32 = 0;
const v3: i32 = 0;
const test4: i32 = 0;

fn swap_fn() -> i32 {
    var bad: i32 = 0;
    var xv: i32 = 0;
    xv = 0;
    if (xv != 0) { bad += 1; }
    xv = off_X42f;
    if (xv != 344) { bad += 1; }
    xv = off_X42f;
    xv = 0;
    var arr: [1]i32 = [0];
    if (off_X != 4) { bad += 1; }
    if (off_X42 != 340) { bad += 1; }
    return bad + arr[0];
}

fn test5() -> i32 {
    return 0;
}

fn a_fn(len: i32) -> i32 {
    var n: i32 = len + 1;
    var arr: [1]i32 = [0];
    return arr[0] + n * 0;
}

fn f() -> i32 {
    return 0;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (i_g != off_PT_f) { bad += 1; }
    if (swap_fn() != 0) { bad += 1; }
    if (v1 != 0) { bad += 1; }
    if (v2 != 0) { bad += 1; }
    if (v3 != 0) { bad += 1; }
    if (test4 != 0) { bad += 1; }
    if (test5() != 0) { bad += 1; }
    if (a_fn(3) != 0) { bad += 1; }
    var t1: [1]i32 = [0];
    var t2: [1]i32 = [0];
    var tx: [1]i32 = [0];
    var t3: i32 = 4;
    if (t3 != 4) { bad += 1; }
    return bad + t1[0] + t2[0] + tx[0];
}
