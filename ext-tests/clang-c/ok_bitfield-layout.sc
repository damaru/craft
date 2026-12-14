// source: refs/rust/src/llvm-project/clang/test/Sema/bitfield-layout.c
// tags: sema layout
// review: fixed restored g2-g14 and their sizeof checks; note says every alignof/offsetof check is dropped
// c-note: expected-no-diagnostics upstream. The C test checks sizeof/alignof/
// offsetof of structs and unions containing zero-width, packed and aligned
// bit-fields through array-length tricks. SafeC has no bit-fields and no
// packing/alignment attributes, so each aggregate keeps its members with their
// declared types (bit widths dropped, anonymous bit-fields omitted) and the
// compile-time CHECKS become runtime checks in main against the layout a plain
// SafeC struct/union gives.  The C expectations are recorded per check in the
// comments; a check that cannot hold for the plain layout is not asserted
// (every alignof and offsetof check is dropped: `alignof` does not lower and
// SafeC has no `offsetof`, so only the sizeof checks remain).
struct a { x: c_char, y: c_char }
struct a2 { x: c_short, y: i32 }
struct a3 { x: c_short }
struct a4 { x: c_short }
union b { x: c_char, y: c_char }
struct c { x: c_char }
union d { x: c_char }
struct e { x: i32, y: i32, z: i32 }
struct f { x: i32, y: i32, z: i32 }
struct s0 { a: [0x32100000]c_char, x: i32, y: i32 }
struct g0 { a: c_char, b: i32, c: c_char }
struct g1 { a: c_char, b: i32, c: c_char }
struct g2 { a: c_char, b: i32, c: c_char }
struct g3 { a: c_char, b: i32, c: c_char }
struct g4 { a: c_char, b: i32, c: c_char }
struct g5 { n: i32 }
struct g6 { n: i32 }
struct g7 { n: i32 }
struct g8 { n: i32 }
struct g9 { a: c_char, b: c_char, c: c_char, d: c_char, e: c_char, i: i32 }
struct g10 { a: c_char, b: c_char, c: c_char, d: c_char, e: c_char, i: i32 }
struct g11 { a: c_char, b: c_longlong, c: c_char }
struct g12 { a: c_char, b: c_longlong, c: c_char }
struct g13 { a: c_char, c: c_char }
struct g14 { a: c_char, c: c_char }

fn main() -> i32 {
    // struct a: C size 5, align 1 (x86_64) / 8, 4 (arm).
    if (sizeof(a) != 2) { return 1; }
    // struct a2: C size 5, align 1.
    if (sizeof(a2) != 8) { return 2; }
    // struct a3: C size 4, align 4 / 1.
    if (sizeof(a3) != 2) { return 3; }
    // struct a4: C size 2, align 1.
    if (sizeof(a4) != 2) { return 4; }
    // union b: C size 1, align 1 (x86_64) / 4, 4 (arm).
    if (sizeof(b) != 1) { return 5; }
    // struct c: C size 4, align 4 / 1.
    if (sizeof(c) != 1) { return 6; }
    // union d: C size 3, align 1 (x86_64) / 4, 4 (arm).
    if (sizeof(d) != 1) { return 7; }
    // struct e: C size 8, align 1.
    if (sizeof(e) != 12) { return 8; }
    // struct f: C size 24, align 8.
    if (sizeof(f) != 12) { return 9; }
    // struct s0: C size 0x32100008, align 4. The size exceeds the C99 minimum
    // range of usize (65535), so the comparison is written with a u64 literal.
    if (sizeof(s0) as u64 != 0x32100008) { return 10; }
    // struct g0: C size 32, align 16, offset of c 17.
    if (sizeof(g0) != 12) { return 11; }
    // struct g1: C size 4, align 4.
    if (sizeof(g1) != 12) { return 12; }
    // struct g2: C size 4, align 4.
    if (sizeof(g2) != 12) { return 13; }
    // struct g3 (packed, aligned(16) field): C size 32, align 16.
    if (sizeof(g3) != 12) { return 14; }
    // struct g4 (packed, aligned(2) field): C size 4, align 2.
    if (sizeof(g4) != 12) { return 15; }
    // struct g5: C size 4, align 4 (the anonymous char:1 shares the unit).
    if (sizeof(g5) != 4) { return 16; }
    // struct g6 (packed): C size 4, align 1.
    if (sizeof(g6) != 4) { return 17; }
    // struct g7: C size 8, align 4 (25 bits do not fit in the byte).
    if (sizeof(g7) != 4) { return 18; }
    // struct g8 (packed): C size 5, align 1.
    if (sizeof(g8) != 4) { return 19; }
    // struct g9: C size 12, align 4 (five 2-bit fields in one unit).
    if (sizeof(g9) != 12) { return 20; }
    // struct g10 (packed): C size 9, align 1.
    if (sizeof(g10) != 12) { return 21; }
    // struct g11: C size 24, align 8 on arm/aarch64/x86_64.
    if (sizeof(g11) != 24) { return 22; }
    // struct g12 (packed): C size 10, align 1.
    if (sizeof(g12) != 24) { return 23; }
    // struct g13: C size 9, align 1 on x86_64 (zero-width long long).
    if (sizeof(g13) != 2) { return 24; }
    // struct g14 (packed): C size 9, align 1 on x86_64.
    if (sizeof(g14) != 2) { return 25; }
    return 0;
}
