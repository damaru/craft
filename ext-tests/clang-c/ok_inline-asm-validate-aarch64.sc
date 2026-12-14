// source: refs/rust/src/llvm-project/clang/test/Sema/inline-asm-validate-aarch64.c
// tags: sema aarch64 inline-asm
// review: ok
// c-note: upstream (-verify with -DVERIFY) expects errors for the "s"
// constraint and for a void "S" input in test_s, and without -DVERIFY the
// arm64 run warns (value size mismatch, fix-it to "%w") on the "r"
// constraints in constraint_r / constraint_r_symbolic /
// constraint_r_symbolic_macro and on read_write_modifier0, while
// read_write_modifier1 is clean. SafeC has no inline assembly, so every
// asm statement is dropped and the expected errors/warnings are folded
// away; the ok_ file is well formed. uint8_t* parameters become i32
// handles (local/global ptr and null to a ptr param do not lower),
// uint8_t results stay c_uchar, and c_long wide_two values are cast
// explicitly (mixed int arithmetic is E300). test_s returns its argument
// (the void asm operand cannot be kept). main added; the C test has none.
fn test_s(i: i32) -> i32 {
    return i;
}

fn constraint_r(addr: i32) -> c_uchar {
    var byte: c_uchar = 0;
    return byte;
}

fn constraint_r_symbolic(addr: i32) -> c_uchar {
    var byte: c_uchar = 0;
    return byte;
}

fn constraint_r_symbolic_macro(addr: i32) -> c_uchar {
    var byte: c_uchar = 0;
    return byte;
}

fn read_write_modifier0(one: i32, two: i32) -> i32 {
    var wide_two: c_long = 0;
    wide_two = wide_two + (two as c_long);
    return one + (wide_two as i32);
}

fn read_write_modifier1(one: i32, two: i32) -> i32 {
    var wide_two: c_long = 0;
    wide_two = wide_two + (two as c_long);
    return one + (wide_two as i32);
}

fn main() -> i32 {
    var bad: i32 = 0;
    var zero: c_uchar = 0;
    if (test_s(4) != 4) { bad += 1; }
    if (constraint_r(0) != zero) { bad += 1; }
    if (constraint_r_symbolic(0) != zero) { bad += 1; }
    if (constraint_r_symbolic_macro(0) != zero) { bad += 1; }
    if (read_write_modifier0(1, 2) != 3) { bad += 1; }
    if (read_write_modifier1(1, 2) != 3) { bad += 1; }
    return bad;
}
