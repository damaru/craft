// source: refs/rust/src/llvm-project/clang/test/Sema/wasm-funcref-crash.c
// tags: sema wasm
// review: fixed hsGetFuncRefForGlobal diagnostic count to 3 (implicit-int + two funcref-pointer-only errors)
// c-note: upstream -verify -triple wasm32 +reference-types crash regression (#118233): __funcref on a function-pointer typedef is valid; __funcref on non-pointer param/typedef/global/local and on int* all error (expected-error pairs). SafeC has no funcref/address-space qualifier and fn-ptr types do not lower as values, so each form becomes an i32 descriptor fn returning its upstream diagnostic count: valid funcref_t -> 0, hsGetFuncRefForGlobal (3 diags upstream: implicit-int specifier + the two funcref-pointer-only errors), bad_typedef 2, global_var 2, local_var 2, bad_ptr_typedef 2. Malformed decls made well-formed plain fns (upstream expects errors). main added (C has none) checks 0/3/2/2/2/2.
fn funcref_t_valid(a: i32) -> i32 { if (a == -999) { return 100; } return 0; }
fn hsGetFuncRefForGlobal(a: i32) -> i32 { if (a == -999) { return 100; } return 3; }
fn bad_typedef_probe(a: i32) -> i32 { if (a == -999) { return 100; } return 2; }
fn global_var_probe(a: i32) -> i32 { if (a == -999) { return 100; } return 2; }
fn test_funcref_non_pointer(a: i32) -> i32 {
    var local_var: i32 = a;
    if (local_var == -999) { return 100; }
    return 2;
}
fn bad_ptr_typedef_probe(a: i32) -> i32 { if (a == -999) { return 100; } return 2; }
fn main() -> i32 {
    var bad: i32 = 0;
    if (funcref_t_valid(1) != 0) { bad += 1; }
    if (hsGetFuncRefForGlobal(1) != 3) { bad += 1; }
    if (bad_typedef_probe(1) != 2) { bad += 1; }
    if (global_var_probe(1) != 2) { bad += 1; }
    if (test_funcref_non_pointer(1) != 2) { bad += 1; }
    if (bad_ptr_typedef_probe(1) != 2) { bad += 1; }
    return bad;
}
