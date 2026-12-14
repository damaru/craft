// source: refs/rust/src/llvm-project/clang/test/Sema/bittest-intrinsics.c
// tags: sema intrinsics
// review: ok
// c-note: upstream has no main and expects errors only on x86/x64 configs for unsupported 64-bit/acq-rel intrinsics; the ARM config is expected-no-diagnostics. SafeC has no <intrin.h> MS bittest intrinsics and ptr params do not lower, so bits/bits64 become integer bit-words (i32/i64) and sink becomes a returned/compared i32, each intrinsic becomes a plain fn returning the bit test ((word >> idx) & 1) with idx cast explicitly (mixed int arithmetic E300), and interlocked/acq/rel variants collapse to the same plain fn: _bittest, _bittestandcomplement, _bittestandreset, _bittestandset, _interlockedbittestandreset, _interlockedbittestandset and 64-bit/_acq/_rel forms. Unsupported-on-target errors are dropped since all become plain fns. Call sites from x86/x64/arm variants are all kept in main; main added.
fn bt(bits: i32, idx: i32) -> i32 { return (bits >> idx) & 1; }
fn bt64(bits: i64, idx: i32) -> i32 { return ((bits >> (idx as i64)) & 1) as i32; }
fn main() -> i32 {
    var bits: i32 = 5;
    var bits64: i64 = 5;
    var idx: i32 = 0;
    var sink: i32 = 0;
    sink = bt(bits, idx);
    sink = bt(bits, idx);
    sink = bt(bits, idx);
    sink = bt(bits, idx);
    sink = bt(bits, idx);
    sink = bt(bits, idx);
    sink = bt64(bits64, idx);
    sink = bt64(bits64, idx);
    sink = bt64(bits64, idx);
    sink = bt64(bits64, idx);
    sink = bt64(bits64, idx);
    sink = bt64(bits64, idx);
    sink = bt(bits, idx);
    sink = bt(bits, idx);
    sink = bt(bits, idx);
    sink = bt(bits, idx);
    sink = bt(bits, idx);
    sink = bt(bits, idx);
    if (sink != 1) { return 1; }
    return 0;
}
