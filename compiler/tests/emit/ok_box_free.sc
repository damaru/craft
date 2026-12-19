// q: Q70
// M6c2: box/unbox heap allocation intrinsics lowered through SIR.
// run: val=42
use io = cinclude("stdio.h");

fn main() -> i32 {
    const p: own(i32) = box(42);
    const v: i32 = unbox(p);
    unsafe { io.printf("val=%d\n", v); }
    if v != 42 { return 1; }
    return 0;
}
