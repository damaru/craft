// source: refs/rust/src/llvm-project/clang/test/Sema/ms_abi-sysv_abi.c
// tags: sema
// review: ok
// c-note: upstream -verify (x86_64-linux): ms_abi/sysv_abi attributes on
// int variables warn ('only applies to function types'), foo3 and bar
// carry both ms_abi and sysv_abi/cdecl (expected-errors for incompatible
// calling conventions), foo4 is redeclared with a conflicting convention
// (expected-error, first decl is the note), bar2 carries sysv_abi+cdecl
// clean. SafeC has no calling-convention attributes, so every attribute
// is dropped and all seven declarations become well-formed plain items
// keeping their shape: var1/var2 become i32 items, foo3 becomes a void
// fn, the ms_abi foo4() and sysv_abi foo4(void) redeclaration pair
// becomes two distinct void fns foo4_ms and foo4_sysv (the conflicting
// redeclaration normalised to distinct names, first decl kept as the
// note shape), bar and bar2 become plain void fns over two i32 params.
// main added for run mode (the C test has none), calls all of them and
// returns 0.
var var1: i32 = 0;
var var2: i32 = 0;

fn foo3() -> void {
}

fn foo4_ms() -> void {
}

fn foo4_sysv() -> void {
}

fn bar(i: i32, j: i32) -> void {
    if (i == j) { }
}

fn bar2(i: i32, j: i32) -> void {
    if (i == j) { }
}

fn main() -> i32 {
    foo3();
    foo4_ms();
    foo4_sysv();
    bar(1, 2);
    bar2(1, 2);
    return 0;
}
