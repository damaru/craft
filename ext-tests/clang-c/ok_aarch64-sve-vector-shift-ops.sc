// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-sve-vector-shift-ops.c
// tags: sema aarch64
// review: ok
// c-note: upstream is a -verify test: every one of the ~500 shifts in lshift()
// and rshift() is rejected, either "invalid operands to binary expression" for
// mismatched SVE vector types or "used type svfloatN_t ... where integer is
// required" for a floating-point operand. The only well-formed shift the file
// is pointing at is a shift whose operands are the same integer width. SafeC
// has no SVE vector types and no libm, so each SVE vector argument becomes a
// scalar i32 and the shift functions perform one valid same-type shift per
// integer vector, which is the shape the errors are guarding. The parameter
// names i8/i16/i32/i64/u8/u32/u64/f16/f32/f64 collide with SafeC type names,
// so they are renamed. main is added for the run-mode area.
fn lshift(p8: i32, p16: i32, p32: i32, p64: i32,
          q8: i32, q16: i32, q32: i32, q64: i32) -> i32 {
    var r: i32 = 0;
    r = r + (p8 << 1);
    r = r + (p16 << 1);
    r = r + (p32 << 1);
    r = r + (p64 << 1);
    r = r + (q8 << 1);
    r = r + (q16 << 1);
    r = r + (q32 << 1);
    r = r + (q64 << 1);
    return r;
}

fn rshift(p8: i32, p16: i32, p32: i32, p64: i32,
          q8: i32, q16: i32, q32: i32, q64: i32) -> i32 {
    var r: i32 = 0;
    r = r + (p8 >> 1);
    r = r + (p16 >> 1);
    r = r + (p32 >> 1);
    r = r + (p64 >> 1);
    r = r + (q8 >> 1);
    r = r + (q16 >> 1);
    r = r + (q32 >> 1);
    r = r + (q64 >> 1);
    return r;
}

fn main() -> i32 {
    var r: i32 = lshift(1, 2, 4, 8, 1, 2, 4, 8);
    r = r + rshift(16, 32, 64, 128, 16, 32, 64, 128);
    return 0;
}
