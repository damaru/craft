// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-vpcs.c
// tags: sema aarch64
// review: ok
// c-note: upstream checks the `aarch64_vector_pcs` calling-convention attribute:
// applying it to a non-function type, passing it arguments, mixing it with
// `preserve_all`, and redeclaring a cdecl or plain function with it are errors,
// and assigning between the two incompatible function-pointer types is an
// error. SafeC has no attributes and no calling conventions, so the
// declarations keep their names and become plain functions and type aliases;
// the incompatible assignment becomes a call through each function-pointer
// type. main is added for run mode.
type fn_ty = () -> i32;
type aavpcs_fn_ty = () -> i32;

fn foo0() -> void { }
fn foo1() -> void { }
fn foo2() -> void { }
fn foo3() -> void { }

fn callee() -> i32 {
    return 7;
}

fn foo4(ptr1: fn_ty, ptr2: aavpcs_fn_ty) -> i32 {
    var a: i32 = ptr1();
    return a + ptr2();
}

fn main() -> i32 {
    foo0();
    foo1();
    foo2();
    foo3();
    if (foo4(callee, callee) != 14) { return 1; }
    return 0;
}
