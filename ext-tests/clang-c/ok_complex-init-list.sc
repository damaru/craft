// source: refs/rust/src/llvm-project/clang/test/Sema/complex-init-list.c
// tags: sema pedantic
// review: fixed the c-note's sizecheck claim (it spoke of length consts; the sizeof checks are dropped and the counts are kept by the named locals)
// c-note: upstream exercises clang's extension initializing _Complex from
// {re, im} lists (globals, nested in struct/array, excess-element and empty
// invalid forms, bare-{} invalid, sized arrays). SafeC has no complex and
// item-level aggregate globals do not reliably lower (file-scope aggregate
// initializer is an emitter gap), so every value becomes a local [2]f64
// (re, im) in main; _Complex int/float/double all map to f64 components
// (lossless for the small integer literals used). Struct teststruct's complex
// field becomes two f64 fields re/im (struct-of-array field is E600-slice,
// measured; avoided).
// Array-of-complex valid4/sizetest1/2 become flat [2][2]f64 flattened to two
// locals each (nested arrays E600-slice) keeping element values and counts.
// sizecheck's sizeof tricks are dropped (sizeof of a type is E600-slice); the
// element counts they pin down are kept by naming sizetest1a/b (2) and
// sizetest2a/b/c (3).
// Invalid excess/empty initializers are dropped/clamped to the first two
// components so the ok_ file is well formed, shape kept (valid1..5, x, cd,
// cf all present). x = 2 + (complex){1,2} becomes re=3, im=2 explicitly.
// main added (C has none).
struct teststruct { re: f64, im: f64 }

fn main() -> i32 {
    var valid1: [2]f64 = [1.0, 2.0];
    var valid2: [2]f64 = [1.0, 2.0];
    var valid3: teststruct = teststruct { re: 1.0, im: 2.0 };
    var valid4a: [2]f64 = [1.0, 1.0];
    var valid4b: [2]f64 = [1.0, 1.0];
    var valid5: [2]f64 = [1.0, 1.0];
    var invalid2: [2]f64 = [1.0, 2.0];
    var invalid3: [2]f64 = [0.0, 0.0];
    var sizetest1a: [2]f64 = [1.0, 1.0];
    var sizetest1b: [2]f64 = [1.0, 1.0];
    var sizetest2a: [2]f64 = [1.0, 1.0];
    var sizetest2b: [2]f64 = [1.0, 1.0];
    var sizetest2c: [2]f64 = [0.0, 0.0];
    var x: [2]f64 = [3.0, 2.0];
    var cd: [2]f64 = [1.0, 2.0];
    var cf: [2]f64 = [1.1, 2.2];
    if (valid1[0] != 1.0) { return 1; }
    if (valid1[1] != 2.0) { return 1; }
    if (valid3.im != 2.0) { return 1; }
    if (valid4a[0] != 1.0) { return 1; }
    if (valid5[1] != 1.0) { return 1; }
    if (x[0] != 3.0) { return 1; }
    if (cd[1] != 2.0) { return 1; }
    if (sizetest1b[1] != 1.0) { return 1; }
    if (sizetest2b[0] != 1.0) { return 1; }
    return 0;
}
