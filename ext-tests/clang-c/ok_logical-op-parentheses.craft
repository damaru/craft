// source: refs/rust/src/llvm-project/clang/test/Sema/logical-op-parentheses.c
// tags: sema
// review: ok
// c-note: upstream expects -Wlogical-op-parentheses warnings ('&&' within
// '||') with fix-its, or no diagnostics under -DSILENCE. An ok_ test must be
// well formed, so every expression is written with the parentheses the
// warning suggests (the SILENCE form), keeping each operand shape: the
// "w00t" string operands become the nonzero constant 1 (str has no truth
// value lowering; a string comparison would not be a logical op), and
// (void)(...) discards become i32 0/1 results summed in main, added since
// the C test has no main. `unsigned` is c_uint; t = 1 as in C. The
// i32 0/1 constants 0/1 in `t && t || 0` etc. are kept as c_uint literals
// via typed locals (a bare 0 as c_uint is E314-adjacent; use m0/m1).
type cu = c_uint;

fn m1() -> cu { return 1; }

fn main() -> i32 {
    var i: cu = 1;
    var t: cu = 1;
    var z: cu = 0;
    var r: i32 = 0;
    if ((i != z) || ((i != z) && (i != z))) { r += 1; }
    if ((t != z) || ((t != z) && (t != z))) { r += 1; }
    if (((t != z) && (t != z)) || (t != z)) { r += 1; }
    if ((i != z) || ((i != z) && (m1() != z))) { r += 1; }
    if (((m1() != z) && (i != z)) || (i != z)) { r += 1; }
    if (((m1() != z) && (t != z)) || (t != z)) { r += 1; }
    if (((t != z) && (t != z)) || (z != z)) { r += 1; }
    if (((m1() != z) && (t != z)) || (t != z)) { r += 1; }
    if ((z != z) || ((t != z) && (t != z))) { r += 1; }
    if ((t != z) || ((t != z) && (m1() != z))) { r += 1; }
    if ((i != z) || ((i != z) && (m1() != z)) || (i != z)) { r += 1; }
    if ((i != z) || ((m1() != z) && (i != z)) || (i != z)) { r += 1; }
    if (((i != z) && (i != z)) || (z != z)) { r += 1; }
    if ((z != z) || ((i != z) && (i != z))) { r += 1; }
    if (r != 14) { return 1; }
    return 0;
}
