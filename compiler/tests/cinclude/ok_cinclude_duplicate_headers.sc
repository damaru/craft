// q: Q65 Q74
// flags: -I tests/cinclude/inc -I compiler/tests/cinclude/inc
// Two cinclude'd headers that both include dup_common.h translate the common
// declarations once, and a hand-written `extern "C" { type NAME; }` reuses
// the header's opaque declaration instead of clashing (E201).
cinclude("dup_a.h");
cinclude("dup_b.h");
extern "C" {
    type dup_handle;
}

fn main() -> i32 {
    const h: ptr dup_handle = null;
    const _ = h;
    unsafe {
        const p: struct_dup_pair = struct_dup_pair { a: 1, b: 2 };
        if dup_a_fn(null) != 0 { return 1; }
        if dup_b_fn(p) != 0 { return 2; }
        if dup_common_fn(3) != 0 { return 3; }
    }
    return 0;
}
