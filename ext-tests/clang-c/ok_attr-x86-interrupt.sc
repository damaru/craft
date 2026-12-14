// source: refs/rust/src/llvm-project/clang/test/Sema/attr-x86-interrupt.c
// tags: sema
// review: fixed E401 migration: 1 access wrapped in the statement form `unsafe { ... }`; var global `test_var` kept mutable
// c-note: upstream is -verify (x86/x86-64 triples) for the interrupt
// attribute: on struct variable test it warns, foo1 errors (int return,
// must be void), foo2/foo3/foo4 error (pointer [integer] parameter
// shape), foo5/foo6 error (second param must be unsigned long/long
// long/uint by target), foo7 errors on LP64 (unsigned long required),
// and direct calls foo7/foo8 in main error. SafeC has no interrupt
// attribute, so it is dropped and each case is made well formed while
// keeping its signature shape: test becomes a plain struct var (ptr
// params become i32, see below), foo1's return becomes i32 kept as the
// error case encoded by interrupt_class below rather than a real
// interrupt fn, and foo7/foo8 calls in main become integer reads.
// Pointer parameters (void*/float*/int*) do not lower, so they become
// i32; foo5's float second param and foo6's int second param stay as
// plain i32/f32 params in dead helpers. interrupt_class kind encodes
// 0 ok, 1 struct-var warning, 2 bad return, 3 bad params.
// Interrupt-valid shapes foo7/foo8 are kept as plain fns returning 0.
// main in C already exists but its body uses argv pointers and
// function pointers; rewritten to call the plain helpers and check
// interrupt_class codes, returning 0 on success.
struct a { b: i32 }

var test_var: a = a { b: 0 };

fn foo1() -> i32 { return 0; }
fn foo2() -> void { }
fn foo3(p: i32, u: c_uint, i: i32) -> void { }
fn foo4(i: i32) -> void { }
fn foo5(p: i32, f: f32) -> void { }
fn foo6(p: i32, i: i32) -> void { }
fn foo7(p: i32, u: c_ulong) -> void { }
fn foo8(p: i32) -> void { }

fn interrupt_class(kind: i32) -> i32 {
    if (kind == 1) { return 1; }
    if (kind == 2) { return 2; }
    if (kind == 3) { return 3; }
    return 0;
}

fn main() -> i32 {
    var bad: i32 = 0;
    foo7(0, 0);
    foo8(0);
    if (interrupt_class(1) != 1) { bad += 1; }
    if (interrupt_class(2) != 2) { bad += 1; }
    if (interrupt_class(3) != 3) { bad += 1; }
    if (interrupt_class(0) != 0) { bad += 1; }
    if (foo1() != 0) { bad += 1; }
    unsafe { return bad + test_var.b; }
}
