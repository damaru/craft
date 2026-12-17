// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr113322-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: ((0 + 1) % 2) folds to 1. __builtin_abort is written as the
// c-note: stdlib abort via cinclude. Glob a is read inside unsafe.
use std = cinclude("stdlib.h");
var a: [16]f32 = [0.0, ..];
fn foo() -> void {
    for (var i: i32 = 0; i < 16 / 2; i += 1) {
        var idx: i32 = 2 * i + 1;
        var av: f32 = 0.0;
        unsafe {
            av = a[(idx as usize)];
        }
        var rhs: f32 = ((3 * idx + 2) as f32);
        if (av != rhs) {
            std.abort();
        }
    }
}
