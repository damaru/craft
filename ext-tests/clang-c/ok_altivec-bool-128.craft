// source: refs/rust/src/llvm-project/clang/test/Parser/altivec-bool-128.c
// tags: parser
// review: fixed E401 migration: 1 access wrapped in the statement form `unsafe { ... }`; var globals `v1_bi128`, `v2_bi128`, `v3_bi128`, ... (+7 more) kept mutable
// c-note: The upstream file expects errors because `__vector bool __int128`
// requires VSX and rejects `signed`/`unsigned`. The ok translation keeps the
// shape: every 128-bit vector bool is a 16-byte vector, here [16]i8, and each
// declared variable keeps its C name. The invalid signed/unsigned spellings
// are not representable and are dropped. Reading a vector bool byte gives an
// i8, so the final sum casts each to i32. No main upstream, so one is added.
type vbool128 = [16]i8;

var v1_bi128: vbool128 = [0, ..];
var v2_bi128: vbool128 = [0, ..];
var v3_bi128: vbool128 = [0, ..];
var v4_bi128: vbool128 = [0, ..];
var v5_bi128: vbool128 = [0, ..];
var v6_bi128: vbool128 = [0, ..];
var v7_bi128: vbool128 = [0, ..];
var v8_bi128: vbool128 = [0, ..];
var v9_bi128: vbool128 = [0, ..];
var v10_bi128: vbool128 = [0, ..];

fn main() -> i32 {
    unsafe { return (v1_bi128[0] as i32) + (v2_bi128[0] as i32) + (v3_bi128[0] as i32) + (v4_bi128[0] as i32)
         + (v5_bi128[0] as i32) + (v6_bi128[0] as i32) + (v7_bi128[0] as i32) + (v8_bi128[0] as i32)
         + (v9_bi128[0] as i32) + (v10_bi128[0] as i32); }
}
