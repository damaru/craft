// source: refs/rust/src/llvm-project/clang/test/Sema/misleading-pragma-align-pack-diagnostics.c
// tags: sema pragma-pack
// review: fixed align_mode writes/reads and the s_val.x read moved into statement-form unsafe blocks (E401)
// c-note: upstream runs twice (-DALIGN_SET_HERE and -DRECORD_ALIGN) over
// `#pragma align = natural|mac68k|reset` around the included header
// pragma-align-pack1.h, expecting warnings that an unterminated pack or a
// non-default alignment modifies struct S in the included file. SafeC has
// no pragmas and no header inclusion of that form, so the two conditional
// branches are flattened to one file with the included struct S kept, each
// align value becomes an i32 mode recorded by a small setter (0 natural,
// 1 mac68k, 2 reset), the `#include` and all expected-warning/notes are
// dropped, and main is added for run mode (the C test has none) asserting
// the modes take effect in order and S.x starts at 0.
struct S { x: i32 }

var align_mode: i32 = 0;
var s_val: S = S { x: 0 };

fn set_align_natural() -> i32 {
    var m: i32 = 0;
    unsafe { align_mode = 0; m = align_mode; }
    return m;
}

fn set_align_mac68k() -> i32 {
    var m: i32 = 0;
    unsafe { align_mode = 1; m = align_mode; }
    return m;
}

fn set_align_reset() -> i32 {
    var m: i32 = 0;
    unsafe { align_mode = 2; m = align_mode; }
    return m;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (set_align_natural() != 0) { bad += 1; }
    if (set_align_mac68k() != 1) { bad += 1; }
    var sx: i32 = 0;
    unsafe { sx = s_val.x; }
    if (sx != 0) { bad += 1; }
    if (set_align_reset() != 2) { bad += 1; }
    return bad;
}
