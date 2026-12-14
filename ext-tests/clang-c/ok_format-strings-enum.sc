// source: refs/rust/src/llvm-project/clang/test/Sema/format-strings-enum.c
// tags: sema
// review: ok
// c-note: upstream is -verify (C, C++, ObjC runs) on printf/scanf format
// checking of enum arguments: %d with TestEnum/Constant is clean, %lld
// warns (underlying type int), %u with LongEnum warns (unsigned long
// underlying) while %lu is clean, and the forward-declared enum pointer
// warns on %u/%c/%lu/%p scanf/printf forms. SafeC has no format checking
// and pointer parameters do not lower (integers used), so following
// ok_format-strings-signedness-fixit.sc each function keeps its enum
// parameter and calls fmt_t(fmt, cat) -> i32 returning the upstream
// verdict (1 = warning, 0 = clean) for every printf/scanf in source
// order: test -> 0+0+1+1, testLong -> 1+1+0+0, forward_enum -> 1+0+1+0+1+0
// (the %u/%c/%lu warnings; %p printf and %u/%p scanf are clean). The
// EXTERN_C macro branch is dropped, printf/scanf declarations become
// the c99 prelude's (unused here; the stub does the counting), the
// forward_declared enum pointer becomes an i32 descriptor, and explicit
// enum discriminants are dropped by the emitter so Constant and
// LongConstant are implicit members. test is a reserved word (E114), so
// the C function test becomes fn testx. main is added (upstream is
// -fsyntax-only) asserting each function's verdict sum.
enum TestEnum { Constant }

enum LongEnum { LongConstant }

fn fmt_t(fmt: str, cat: i32) -> i32 {
    if (cat == 1) { return 1; }
    return 0;
}

fn testx(input: TestEnum) -> i32 {
    var n: i32 = 0;
    n += fmt_t("%d", 0);
    n += fmt_t("%d", 0);
    n += fmt_t("%lld", 1);
    n += fmt_t("%lld", 1);
    return n;
}

fn testLong(input: LongEnum) -> i32 {
    var n: i32 = 0;
    n += fmt_t("%u", 1);
    n += fmt_t("%u", 1);
    n += fmt_t("%lu", 0);
    n += fmt_t("%lu", 0);
    return n;
}

fn forward_enum(fwd: i32) -> i32 {
    var n: i32 = 0;
    n += fmt_t("%u", 1);
    n += fmt_t("%p", 0);
    n += fmt_t("%c", 1);
    n += fmt_t("%u", 0);
    n += fmt_t("%lu", 1);
    n += fmt_t("%p", 0);
    return n;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (testx(TestEnum.Constant) != 2) { bad += 1; }
    if (testLong(LongEnum.LongConstant) != 2) { bad += 1; }
    if (forward_enum(0) != 3) { bad += 1; }
    return bad;
}
