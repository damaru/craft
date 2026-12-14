// source: refs/rust/src/llvm-project/clang/test/C/drs/dr335.c
// tags: dr c89 c99 c11 c17 c2x
// review: ok
// c-note: upstream is FileCheck on LLVM IR for _Bool bit-field load/~/
// truncate-to-bool/store. SafeC has no bit-fields and bool locals do not
// lower, so _Bool field becomes i32 0/1 field (item-level struct with
// i32 field) and the C sequence is transliterated: load field, mask to
// 1 bit, complement (~ in i32, ~1=-2), then convert back to 0/1
// (nonzero->1) and store. bits={1}; bits.bbf1 = ~bits.bbf1; stores 1.
// main added (C has none).
struct Bits335 { bbf1: i32 }

fn dr335() -> i32 {
    var bits: Bits335 = Bits335 { bbf1: 1 };
    var loaded: i32 = bits.bbf1 & 1;
    var flipped: i32 = ~loaded;
    if (flipped != 0) { bits.bbf1 = 1; } else { bits.bbf1 = 0; }
    if (bits.bbf1 != 1) { return 1; }
    return 0;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (dr335() != 0) { bad += 1; }
    return bad;
}
