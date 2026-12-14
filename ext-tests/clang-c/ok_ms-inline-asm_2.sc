// source: refs/rust/src/llvm-project/clang/test/Sema/ms-inline-asm.c
// tags: sema ms-inline-asm
// review: fixed read-only globals y/global_v became const (E401)
// c-note: upstream -verify (Sema): t1 bare `__asm __asm` error, f()
// with five asm-error blocks (unknown directive, 1+=2, 1+++, LENGTH /
// SIZE / TYPE of undeclared bar) interleaved with real f() calls,
// rdar15318432 (~15 / x operands, the lexer-restore crash regress),
// t2(int*,int) with arr/global memory operands mostly clean except
// arr[i]/global[i]/[arr+i] two-symbol errors, t3/t4 field-lookup
// errors on anonymous struct A, test_operand_size word-pointer error,
// t5/t6 __declspec(naked) fns (t5 param ref errors, t6 global clean),
// and t7-t12 goto-to-asm-label / asm-label errors and warnings.
// SafeC has no inline assembly, no goto, naked attributes or ptr
// params (ptr param does not lower), so every asm block is dropped
// and each error form is made well formed keeping its shape: t1/f/
// rdar/t3/t4/test_operand_size/t7-t12 become empty void fns (t4's
// anonymous A becomes a named struct, unused), t2's int* param
// becomes an i32 descriptor and it returns 0, t5/t6 become plain
// i32 fns (t6 keeps a file-scope y global read, t5 returns its param
// computed into a local since assigning to a param is E003), and the
// five f() interleavings collapse to the calls themselves. main is
// added for run mode (upstream is -fsyntax-only) calling t2/t5/t6
// and the void stubs, asserting y reads 0.
struct A_ty { a: i32, b: i32 }

const y: i32 = 0;
const global_v: i32 = 0;

fn t1() -> void {
}

fn f() -> void {
    var foo: i32 = 0;
}

fn rdar15318432() -> void {
    var x: i32 = 0;
}

fn t2(arr: i32, i: i32) -> i32 {
    var n: i32 = arr + i + global_v;
    return 0;
}

fn t3() -> void {
}

fn t4() -> void {
    var a: A_ty = A_ty { a: 0, b: 0 };
}

fn test_operand_size() -> void {
}

fn t5(x: i32) -> i32 {
    var r: i32 = x;
    return r;
}

fn t6(x: i32) -> i32 {
    var r: i32 = y + x;
    return r - x;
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

fn t12() -> void {
}

fn main() -> i32 {
    var bad: i32 = 0;
    t1();
    f();
    rdar15318432();
    if (t2(0, 0) != 0) { bad += 1; }
    t3();
    t4();
    test_operand_size();
    if (t5(0) != 0) { bad += 1; }
    if (t6(0) != 0) { bad += 1; }
    t7();
    t8();
    t9();
    t10();
    t11();
    t12();
    if (y != 0) { bad += 1; }
    return bad;
}
