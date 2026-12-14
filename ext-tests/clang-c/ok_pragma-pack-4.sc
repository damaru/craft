// source: refs/rust/src/llvm-project/clang/test/Sema/pragma-pack-4.c
// tags: sema pragma-pack
// review: fixed main's tautological `rem64 == 0` check is removed; the dropped sizeof assertion is recorded in the c-note
// c-note: upstream is -verify -fsyntax-only expected-no-diagnostics for both
// i686- and x86_64-darwin9: `#pragma pack(4)` with three aligned(8) fields
// (long long a/b, unsigned int c) and int d[12] in s0, then s1 {int a[15];
// struct s0 b} has sizeof a multiple of 64. SafeC has no preprocessor pragmas
// and no aligned attributes, and sizeof does not lower (E600-slice), so the
// pragmas/attributes are dropped, the array fields are flattened to lane
// fields (a struct field that is an array fails E600-slice: d0..d11 in s0,
// a0..a14 in s1). The `arr0[((sizeof(struct s1) % 64) == 0) ? 1 : -1]`
// assertion is dropped: no sizeof form lowers (E600-slice), so the
// underlying layout claim (s1's size is a multiple of 64 under pack(4) with
// the aligned(8) fields) cannot be asserted at run time and is only recorded
// here. main is added for run mode (upstream is -fsyntax-only) and
// instantiates both structs, which exercises the nested-aggregate
// initialiser that the flattened lane fields need.
struct s0 {
    a: c_longlong, b: c_longlong, c: c_uint,
    d0: i32, d1: i32, d2: i32, d3: i32, d4: i32, d5: i32,
    d6: i32, d7: i32, d8: i32, d9: i32, d10: i32, d11: i32
}

struct s1 {
    a0: i32, a1: i32, a2: i32, a3: i32, a4: i32, a5: i32, a6: i32, a7: i32,
    a8: i32, a9: i32, a10: i32, a11: i32, a12: i32, a13: i32, a14: i32,
    b: s0
}

fn main() -> i32 {
    var bad: i32 = 0;
    var v0: s0 = s0 { a: 1, b: 2, c: 3, d0: 0, d1: 0, d2: 0, d3: 0, d4: 0, d5: 0, d6: 0, d7: 0, d8: 0, d9: 0, d10: 0, d11: 4 };
    var v1: s1 = s1 { a0: 1, a1: 0, a2: 0, a3: 0, a4: 0, a5: 0, a6: 0, a7: 0, a8: 0, a9: 0, a10: 0, a11: 0, a12: 0, a13: 0, a14: 0, b: v0 };
    if (v0.d11 != 4) { bad += 1; }
    if (v1.b.b != 2) { bad += 1; }
    if (v1.a0 != 1) { bad += 1; }
    return bad;
}
