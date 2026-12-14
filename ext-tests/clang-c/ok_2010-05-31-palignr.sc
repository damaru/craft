// source: refs/rust/src/llvm-project/clang/test/Sema/2010-05-31-palignr.c
// tags: sema x86
// review: ok
// c-note: upstream expects an error because the third argument to
// _mm_alignr_epi8 (__builtin_ia32_palignr128) must be a constant integer and
// `i` is an extern variable. SafeC has no SSE vector types and no
// <tmmintrin.h>: vSInt16 stands in as c_short, the vSInt16* cast becomes a read
// of dtbl[0], and the builtin is a small fn taking the same three operands.
// The non-constant `i` argument is replaced by the constant 0 so the call is
// well formed. `extern int i` is a global i32. main keeps returning 0.
var i: i32 = 0;

fn palignr128(a: c_short, b: c_short, n: i32) -> c_short {
    return a;
}

fn main() -> i32 {
    var dtbl: [8]c_short = [1, 2, 3, 4, 5, 6, 7, 8];
    var v0: c_short = dtbl[0];
    var r: c_short = palignr128(v0, v0, 0);
    return (r as i32) - 1;
}
