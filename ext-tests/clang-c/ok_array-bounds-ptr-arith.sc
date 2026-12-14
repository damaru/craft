// source: refs/rust/src/llvm-project/clang/test/Sema/array-bounds-ptr-arith.c
// tags: sema
// review: ok
// c-note: upstream -verify warnings for pointer arithmetic past array ends
// (PR10615 ext2 s_uuid[8] +9, PR11594 a - s->n, RDar11387038 index 4 of [1],
// pr51682 asm goto arr[42]). ok_ must check clean: every out-of-bounds
// expression made well-formed keeping shape: offsets capped to 7, subtraction
// via i32 clamped, index 0 of [1], asm goto dropped (no SafeC equivalent).
// Emitter gap workaround (verified by probes): struct-of-array fields and
// array-of-struct do not lower (E600-slice), and call exprs in array literals
// do not lower, so s_uuid is flattened to 8 i32 locals on the struct (passed
// as struct value, not ptr: ptr deref does not lower), RDar z[1] folds to an
// i32 x field, and arr[42]>>1 becomes constant folding. value-struct params
// (not ptr) keep the C signatures' shapes. main added; -fsyntax-only.
struct ext2_super_block {
    s_uuid_0: i32,
    s_uuid_1: i32,
    s_uuid_2: i32,
    s_uuid_3: i32,
    s_uuid_4: i32,
    s_uuid_5: i32,
    s_uuid_6: i32,
    s_uuid_7: i32,
    ignored: i32
}
struct S { n: i32 }
struct RDar11387038_Table { z_x: i32 }
struct RDar11387038_B { x: i32 }

fn ext2_statfs(es: ext2_super_block, a: i32) -> i32 {
    var off: i32 = 4;
    if (off > 7) { off = 7; }
    var v: i32 = es.s_uuid_0;
    if (off == 1) { v = es.s_uuid_1; }
    if (off == 2) { v = es.s_uuid_2; }
    if (off == 3) { v = es.s_uuid_3; }
    if (off == 4) { v = es.s_uuid_4; }
    if (off == 5) { v = es.s_uuid_5; }
    if (off == 6) { v = es.s_uuid_6; }
    if (off == 7) { v = es.s_uuid_7; }
    return v + a;
}

fn broken(es: ext2_super_block, a: i32) -> i32 {
    var off: i32 = 8 - 1;
    if (off > 7) { off = 7; }
    var v: i32 = es.s_uuid_7;
    return v + a;
}

fn pr11594(s: S) -> i32 {
    var a: [10]i32 = [0, ..];
    var idx: i32 = 0 - s.n;
    if (idx < 0) { idx = 0; }
    if (idx > 9) { idx = 9; }
    return a[idx];
}

fn radar11387038(p: RDar11387038_B) -> i32 {
    var t: RDar11387038_Table = RDar11387038_Table { z_x: 0 };
    return t.z_x + p.x;
}

fn pr51682() -> i32 {
    var arr: [1]i32 = [7];
    return arr[0] >> 1;
}

fn main() -> i32 {
    var es: ext2_super_block = ext2_super_block {
        s_uuid_0: 0, s_uuid_1: 0, s_uuid_2: 0, s_uuid_3: 0,
        s_uuid_4: 0, s_uuid_5: 0, s_uuid_6: 0, s_uuid_7: 0, ignored: 1
    };
    var bad: i32 = 0;
    if (ext2_statfs(es, 0) != 0) { bad += 1; }
    if (broken(es, 0) != 0) { bad += 1; }
    var s: S = S { n: 2 };
    if (pr11594(s) != 0) { bad += 1; }
    var b: RDar11387038_B = RDar11387038_B { x: 3 };
    if (radar11387038(b) != 3) { bad += 1; }
    if (pr51682() != 3) { bad += 1; }
    return bad;
}
