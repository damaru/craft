// source: refs/rust/src/llvm-project/clang/test/Parser/pragma-options.c
// tags: parser
// review: fixed E401: the two written descriptor globals stay `var`, each write and read is statement-form `unsafe`
// c-note: upstream is -verify syntax-only with -Wno-pragma-pack: bare
// `#pragma options`, `#pragma options align` without `=`, `#pragma options
// align =` without identifier, `#pragma options align = foo` (invalid) and
// `#pragma options align = reset foo` (extra tokens), and the same five
// shapes for `#pragma align`, are all expected-warnings; the valid
// natural/reset/mac68k/power forms for both spellings are quiet. SafeC has no
// preprocessor pragmas, so every pragma is dropped. The pragma settings
// become i32 descriptors recorded by a setter so the valid forms stay visible
// (natural=0 reset=1 mac68k=2 power=3 packed=4): the options setter records
// in opt_mode, the align setter in align_mode. The invalid forms are dropped
// (an ok_ file must check clean; the expected-warnings are recorded here).
// `struct S { char a[3]; #pragma align=packed struct T { char b; int c; } d; }`
// (PR13580) keeps its shape with the array flattened to lane fields (a struct
// field that is an array fails E600-slice: a0/a1/a2) and the nested struct
// named ST with field d. main is added for run mode (upstream is
// -fsyntax-only) and asserts the modes land in order and S starts zeroed.
// The two descriptor globals are written, so they stay `var` and each
// write/read is statement-form `unsafe` (ISS-173).
struct ST { b: c_char, c: i32 }

struct S { a0: c_char, a1: c_char, a2: c_char, d: ST }

var opt_mode: i32 = 0;

var align_mode: i32 = 0;

fn set_opt_natural() -> i32 {
    unsafe { opt_mode = 0; }
    unsafe { return opt_mode; }
}

fn set_opt_reset() -> i32 {
    unsafe { opt_mode = 1; }
    unsafe { return opt_mode; }
}

fn set_opt_mac68k() -> i32 {
    unsafe { opt_mode = 2; }
    unsafe { return opt_mode; }
}

fn set_opt_power() -> i32 {
    unsafe { opt_mode = 3; }
    unsafe { return opt_mode; }
}

fn set_align_natural() -> i32 {
    unsafe { align_mode = 0; }
    unsafe { return align_mode; }
}

fn set_align_reset() -> i32 {
    unsafe { align_mode = 1; }
    unsafe { return align_mode; }
}

fn set_align_mac68k() -> i32 {
    unsafe { align_mode = 2; }
    unsafe { return align_mode; }
}

fn set_align_power() -> i32 {
    unsafe { align_mode = 3; }
    unsafe { return align_mode; }
}

fn set_align_packed() -> i32 {
    unsafe { align_mode = 4; }
    unsafe { return align_mode; }
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (set_opt_natural() != 0) { bad += 1; }
    if (set_opt_reset() != 1) { bad += 1; }
    if (set_opt_mac68k() != 2) { bad += 1; }
    if (set_opt_power() != 3) { bad += 1; }
    if (set_align_natural() != 0) { bad += 1; }
    if (set_align_reset() != 1) { bad += 1; }
    if (set_align_mac68k() != 2) { bad += 1; }
    if (set_align_power() != 3) { bad += 1; }
    if (set_align_packed() != 4) { bad += 1; }
    var s: S = S { a0: 0, a1: 0, a2: 0, d: ST { b: 0, c: 0 } };
    if (s.a1 != 0) { bad += 1; }
    if (s.d.c != 0) { bad += 1; }
    return bad;
}
