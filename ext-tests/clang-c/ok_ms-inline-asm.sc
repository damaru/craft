// source: refs/rust/src/llvm-project/clang/test/Parser/ms-inline-asm.c
// tags: parser ms-inline-asm
// review: ok
// c-note: upstream -verify parses MS __asm blocks in t1-t15: macro and
// plain forms (t1-t4), comment-brace tricks and empty blocks (t5),
// t6 returns 10 past single-line asm, pushes/movs/nops (t7/t8/t9),
// nested/third-level asm braces and do-while asm (t10/t11), and error
// forms kept well-formed here: undeclared label in jmp (t12 becomes a
// plain i32 return shape), unknown token in expression (t13), offset
// of an enum constant (t14: the block-scoped enum becomes a
// file-scope enum and the operand an i32 mov shape), bit-field asm
// operands (t15: bit-fields become plain c_uint fields and the asm is
// dropped), and the truncated final t_fail (nested __asm { never
// closed). SafeC has no inline assembly, so every __asm form is
// dropped: t1-t5/t7-t9/t15 become empty void fns, t6 keeps `return 10`
// with the asm lines removed, t10/t11 empty, t12/t13 become i32 fns
// returning 0, t14 returns `eax` modelled as a local set from the enum
// value, and t_fail returns 0. main is added for run mode (the C test
// has none) calling t6 (==10), t12, t13, t14, t_fail and t15 via a
// local S value.
enum A_enum { A_val, B_val }

struct S { bf1: c_uint, bf2: c_uint }

fn t1() -> void {
}

fn t2() -> void {
}

fn t3() -> void {
}

fn t4() -> void {
}

fn t5() -> void {
}

fn t6() -> i32 {
    return 10;
}

fn t7() -> void {
}

fn t8() -> void {
}

fn t9() -> void {
}

fn t10() -> void {
}

fn t11() -> void {
}

fn t12() -> i32 {
    return 0;
}

fn t13() -> i32 {
    return 0;
}

fn t14() -> i32 {
    var eax: i32 = 0;
    eax = A_enum.A_val as i32;
    return eax;
}

fn t15() -> void {
    var s: S = S { bf1: 0, bf2: 0 };
}

fn t_fail() -> i32 {
    return 0;
}

fn main() -> i32 {
    var bad: i32 = 0;
    t1();
    t2();
    t3();
    t4();
    t5();
    if (t6() != 10) { bad += 1; }
    t7();
    t8();
    t9();
    t10();
    t11();
    if (t12() != 0) { bad += 1; }
    if (t13() != 0) { bad += 1; }
    if (t14() != 0) { bad += 1; }
    t15();
    if (t_fail() != 0) { bad += 1; }
    return bad;
}
