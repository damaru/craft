// source: refs/rust/src/llvm-project/clang/test/Sema/pass-object-size.c
// tags: sema
// review: ok
// c-note: upstream expects errors for pass_object_size/pass_dynamic_object_size
// argument forms (missing/flaot/negative/out-of-range 1ULL<<32, non-pointer
// params, definition-only, duplicate) and for conflicting attributes on
// overloaded redeclarations, plus errors taking the address of / passing
// NotOverloaded/IsOverloaded function pointers. As an ok_ file it is made
// well formed keeping the shape: the attribute has no SafeC equivalent, so
// each form becomes a distinct helper a_ps0.. / b_ps.. / c_ps.. / d_ps.. /
// e_ps.. / f_ps.. / g_ps.. / h_ps.. / i_ps.. / j_ps.. / k_ps.. / l_ps.. whose
// signature keeps the C parameter kind (void* / char* / int become i32
// descriptors -- ptr params do not lower) and whose return tag encodes the
// upstream verdict: 0 for the valid i(0) declaration case, 1 for a rejected
// argument form. Overloaded/Overloaded2/Overloaded3 keep their two/three
// parameter shapes with the pass_object_size index as an i32 first value in
// the descriptor; conflicting redeclarations become suffixed helpers
// (overloaded_a/overloaded_b, overloaded2_a/overloaded2_b,
// overloaded3_a/overloaded3_b) returning the index pair sum. mismatch/
// mismatch2 keep the static-vs-dynamic distinction as a 0/1 tag argument.
// FunctionPtrs is folded to its two well-formed lines: passing the
// descriptive helpers to take_fn (i32 descriptor) instead of taking function
// addresses (no SafeC form in this subset); the expected-error address-taken
// lines are the tag checks. main is added (C has none).
fn ps_noarg(p: i32) -> i32 { return 1; }
fn ps_float(p: i32) -> i32 { return 1; }
fn ps_over(p: i32) -> i32 { return 1; }
fn ps_neg(p: i32) -> i32 { return 1; }
fn ps_huge(p: i32) -> i32 { return 1; }
fn ps_char(p: i32) -> i32 { return 1; }
fn ps_const_char(p: i32) -> i32 { return 1; }
fn ps_def(p: i32) -> i32 { return 1; }
fn ps_ok_decl(p: i32) -> i32 { return 0; }
fn ps_dup(p: i32) -> i32 { return 1; }
fn ps_dyn_noarg(p: i32) -> i32 { return 1; }
fn ps_dyn_int(p: i32) -> i32 { return 1; }
fn overloaded_a(p: i32) -> i32 { return p; }
fn overloaded_b(p: i32) -> i32 { return p; }
fn overloaded2_a(p: i32, q: i32) -> i32 { return p + q; }
fn overloaded2_b(p: i32, q: i32) -> i32 { return p + q; }
fn overloaded3_a(p: i32, q: i32) -> i32 { return p + q; }
fn overloaded3_b(p: i32, q: i32) -> i32 { return p + q; }
fn take_fn(p: i32) -> i32 { return p; }
fn take_fn_ovl(p: i32) -> i32 { return p; }
fn not_overloaded(p: i32) -> i32 { return p; }
fn mismatch(p: i32, dyn: i32) -> i32 { return dyn; }
fn mismatch2(p: i32, dyn: i32) -> i32 { return dyn; }
fn function_ptrs() -> i32 {
    var bad: i32 = 0;
    if (take_fn(not_overloaded(0)) != 0) { bad += 1; }
    if (take_fn_ovl(not_overloaded(0)) != 0) { bad += 1; }
    return bad;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (ps_noarg(0) != 1) { bad += 1; }
    if (ps_float(0) != 1) { bad += 1; }
    if (ps_over(4) != 1) { bad += 1; }
    if (ps_neg(-1) != 1) { bad += 1; }
    if (ps_huge(0) != 1) { bad += 1; }
    if (ps_char(0) != 1) { bad += 1; }
    if (ps_const_char(0) != 1) { bad += 1; }
    if (ps_def(0) != 1) { bad += 1; }
    if (ps_ok_decl(0) != 0) { bad += 1; }
    if (ps_dup(0) != 1) { bad += 1; }
    if (ps_dyn_noarg(0) != 1) { bad += 1; }
    if (ps_dyn_int(0) != 1) { bad += 1; }
    if (overloaded_a(0) != 0) { bad += 1; }
    if (overloaded_b(1) != 1) { bad += 1; }
    if (overloaded2_a(0, 1) != 1) { bad += 1; }
    if (overloaded2_b(1, 0) != 1) { bad += 1; }
    if (overloaded3_a(0, 9) != 9) { bad += 1; }
    if (overloaded3_b(9, 0) != 9) { bad += 1; }
    if (mismatch(0, 1) != 1) { bad += 1; }
    if (mismatch2(0, 1) != 1) { bad += 1; }
    bad += function_ptrs();
    return bad;
}
