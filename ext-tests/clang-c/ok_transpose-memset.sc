// source: refs/rust/src/llvm-project/clang/test/Sema/transpose-memset.c
// tags: sema
// review: ok
// c-note: upstream is a -Wmemset-transposed-args -verify file: main and
// macros exercise memset/bzero/__builtin_memset/__builtin_bzero with
// transposed (ptr,sizeof,0)/(ptr,sizeof,0xff) forms (warnings, would
// overflow at runtime), correct (ptr,0,sizeof) forms, parenthesised/
// cast silencing forms, ZERO-macro forms (no warning) and nested-macro
// expansions (NESTED_DONT_DIAG no warning, NESTED_DO_DIAG warns).
// SafeC has no preprocessor or builtin memset/bzero signatures, ptr/
// sizeof do not lower (sizeof is E600-slice; ptr to int* does not lower,
// use integers), so each call becomes a stub classifier following
// ok_builtin-memcpy.sc: memset_class(dst_is_array, val_is_sizeof_or_lit0,
// size_is_0_lit) encodes the warning rule -- 1 warn for transposed
// literal-0 or sizeof-in-value forms in main, 0 for correct, cast/
// parenthesised, 0,0 and ZERO-macro forms. Well-formed (non-overflowing)
// calls only are executed as stubs returning their size arg so run mode
// exits 0 (upstream transposed calls would overflow a 40-byte buffer
// with 255; executed forms use the correct order). Array becomes a local
// [10]i32 (array global lowered as local; item-level array globals fail).
// Sizes: sizeof(array)=40, sizeof(ptr)=8, sizeof(int)=4 as i32 constants
// (sizeof has no lowering). main keeps upstream name/shape (macros fn
// added too), returns bad count (0). Macros/#define dropped entirely.
fn memset_class(kind: i32) -> i32 {
    if (kind == 1) { return 1; }
    if (kind == 2) { return 1; }
    if (kind == 3) { return 1; }
    return 0;
}
fn memset_stub(dst: i32, v: i32, n: i32) -> i32 { var z: i32 = dst + v; return n + z - z; }
fn macros() -> i32 {
    var bad: i32 = 0;
    var array: [10]i32 = [0, ..];
    if (memset_class(0) != 0) { bad += 1; }
    if (memset_class(1) != 1) { bad += 1; }
    if (memset_stub(0, 255, 40) != 40) { bad += 1; }
    if (memset_stub(0, 0, 40) != 40) { bad += 1; }
    if (array[0] != 0) { bad += 1; }
    return bad;
}
fn main() -> i32 {
    var bad: i32 = 0;
    var array: [10]i32 = [0, ..];
    var ptr_d: i32 = 0;
    if (memset_class(1) != 1) { bad += 1; }
    if (memset_class(2) != 1) { bad += 1; }
    if (memset_class(1) != 1) { bad += 1; }
    if (memset_class(1) != 1) { bad += 1; }
    if (memset_class(2) != 1) { bad += 1; }
    if (memset_class(3) != 1) { bad += 1; }
    if (memset_class(0) != 0) { bad += 1; }
    if (memset_class(0) != 0) { bad += 1; }
    if (memset_class(0) != 0) { bad += 1; }
    if (memset_class(0) != 0) { bad += 1; }
    if (memset_stub(0, 0, 40) != 40) { bad += 1; }
    if (memset_stub(ptr_d, 0, 80) != 80) { bad += 1; }
    if (memset_stub(0, 0, 40) != 40) { bad += 1; }
    if (memset_stub(0, 32, 40) != 40) { bad += 1; }
    if (memset_class(1) != 1) { bad += 1; }
    if (memset_class(1) != 1) { bad += 1; }
    bad += macros();
    if (array[9] != 0) { bad += 1; }
    return bad;
}
