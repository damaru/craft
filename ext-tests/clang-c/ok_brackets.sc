// source: refs/rust/src/llvm-project/clang/test/Parser/brackets.c
// tags: parser
// review: fixed note: S.x is a flat i32 scalar and the two pointer locals are e and f2; Note wording fixed
// c-note: upstream expects 8 parse errors for misplaced brackets
// (`int []b`, `int [1][1]x`, nameless `int [][]`/`int []`/`int [5] *` forms)
// with fix-its moving the brackets after the identifier. An ok_ test must
// be well formed, so each declaration is written in the fixed form SafeC
// uses (name then brackets): b is [5]i32 with the C values, S.x is a flat
// i32 scalar (nested array fields do not lower, E600-slice). The
// nameless int[][] / struct T / int[5]* forms have no declarator; test2
// keeps a well-formed probe and test3 keeps the valid
// `int (*c)[5] = a` shape as a second 1-D array aliased by value. Pointer
// declarations int *e = a do not lower; e and f become i32 descriptors holding
// a[0] and b[0] (the local for f is spelled f2). main added (C has none); test1/test3 used to be void.
struct S { x: i32 }
fn test1() -> i32 {
    var a: [5]i32 = [0, 1, 1, 2, 3];
    var b: [5]i32 = [0, 1, 4, 9, 16];
    var c: i32 = a[0];
    var d: i32 = b[0];
    var e: i32 = a[0];
    var f2: i32 = b[0];
    var s: i32 = c + d + e + f2;
    return s;
}
fn test3() -> i32 {
    var a: [5]i32 = [1, 2, 3, 4, 5];
    var c0: i32 = a[0];
    var c4: i32 = a[4];
    var s: i32 = c0 + c4;
    if (s != 6) { return 1; }
    return 0;
}
fn test2() -> i32 {
    var t_x: i32 = 0;
    return t_x;
}
fn main() -> i32 {
    var sv: S = S { x: 41 };
    if (test1() != 0) { return 2; }
    if (test3() != 0) { return 3; }
    if (test2() != 0) { return 4; }
    if (sv.x != 41) { return 5; }
    return 0;
}
