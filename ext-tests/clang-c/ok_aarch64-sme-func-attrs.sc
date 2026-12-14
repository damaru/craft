// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-sme-func-attrs.c
// tags: sema aarch64
// review: fixed added the omitted declarations (full state-conflict matrix incl. zt0, invalid __arm_new/__arm_in, redecl pairs, non_za/shared_za/new_za definitions, spill/fill, locally-streaming and callback-parameter VL helpers) so every upstream declaration is present; c-note updated
// c-note: upstream is a large conformance test for the SME function attributes
// (__arm_streaming, __arm_streaming_compatible, __arm_new/__arm_inout/
// __arm_preserves/__arm_agnostic/__arm_locally_streaming), their interactions,
// function-pointer conversions and an expected error/warning for each bad
// combination. SafeC has no function attributes at all, so every attribute is
// dropped: each declaration keeps its name and signature and the invalid
// combinations (which would only be errors because of the attributes) become
// plain functions. Two further restructurings: functions that return a
// function-pointer type emit invalid C, so their pointer-returning form is
// rewritten as a function that takes the callback and invokes it; and the
// __SVInt8_t vector type becomes i32. The C++ template branch (#ifdef
// __cplusplus), the static_asserts over it, the templated/overload blocks and
// the virtual-member-function overrides are dropped; so are the two forms that
// have no SafeC counterpart at all: the `int invalid_type_for_attribute`
// variable (an attribute on a non-function type) and the file-scope
// `int global = shared_za_initializer();` (a non-constant initialiser). The
// `void redecl*(void)` pairs keep one definition each, since without
// attributes they would collide. The VL-dependent streaming-mode UB warnings
// have no counterpart. main is added for the run-mode area.

// Valid attributes

fn sme_arm_streaming() -> void {}

fn sme_arm_streaming_compatible() -> void {}

fn sme_arm_new_za() -> void {}

fn sme_arm_shared_za() -> void {}

fn sme_arm_preserves_za() -> void {}

fn sme_arm_agnostic() -> void {}

fn sme_arm_streaming_new_za() -> void {}

fn sme_arm_streaming_shared_za() -> void {}

fn sme_arm_streaming_preserves_za() -> void {}

fn sme_arm_sc_new_za() -> void {}

fn sme_arm_sc_shared_za() -> void {}

fn sme_arm_sc_preserves_za() -> void {}

fn sme_arm_locally_streaming() -> void {}

fn sme_arm_streaming_and_locally_streaming() -> void {}

fn sme_arm_streaming_and_streaming_compatible() -> void {}

fn sme_arm_ls_new_za() -> void {}

fn sme_arm_ls_shared_za() -> void {}

fn sme_arm_ls_preserves_za() -> void {}

// Valid attributes on function pointers

type fptrty1 = () -> void;
type fptrty2 = () -> void;
type fptrty3 = () -> void;
type fptrty4 = () -> void;
type fptrty6 = () -> void;
type fptrty7 = () -> void;

fn streaming_ptr() -> void {}

fn call_streaming_func(f: fptrty1) -> void { f(); }

fn streaming_compatible_ptr() -> void {}

fn call_sc_func(f: fptrty2) -> void { f(); }

fn shared_za_ptr() -> void {}

fn call_shared_za_func(f: fptrty3) -> void { f(); }

fn preserves_za_ptr() -> void {}

fn call_preserve_za_func(f: fptrty4) -> void { f(); }

fn cast_nza_func_to_normal(f: fptrty6) -> void { f(); }

fn cast_ls_func_to_normal(f: fptrty6) -> void { f(); }

// Invalid attributes (plain functions once the attributes are dropped)

fn streaming_mode() -> void {}

fn streaming_compatible() -> void {}

fn new_shared_za() -> void {}

fn new_preserves_za() -> void {}

fn streaming_ptr_invalid() -> void {}

fn invalid_streaming_func(f: fptrty7) -> void { f(); }

fn function_no_prototype() -> void {}

fn sme_arm_agnostic_shared_za_zt0() -> void {}

fn sme_arm_agnostic_shared_za_za() -> void {}

fn sme_arm_agnostic_shared_za_za_rev() -> void {}

fn sme_arm_agnostic_arm_new_zt0() -> void {}

fn sme_arm_agnostic_arm_new_za() -> void {}

// Function-pointer conversion types. The C functions that return one of these
// pointers are rewritten to accept and invoke the callback.

type n_ptrty = () -> void;
type s_ptrty = () -> void;
type sc_ptrty = () -> void;
type sz_ptrty = () -> void;
type pz_ptrty = () -> void;

fn return_valid_streaming_fptr(f: s_ptrty) -> void { f(); }

fn return_valid_streaming_compatible_fptr(f: sc_ptrty) -> void { f(); }

fn return_valid_shared_za_fptr(f: sz_ptrty) -> void { f(); }

fn return_valid_preserves_za_fptr(f: pz_ptrty) -> void { f(); }

// Function-pointer conversions that upstream rejects: the returned pointer has
// a different SME attribute from the parameter, so each becomes a callback
// parameter that is invoked (the same shape as the valid forms above).

fn return_invalid_fptr_streaming_normal(f: n_ptrty) -> void { f(); }

fn return_invalid_fptr_normal_streaming(f: s_ptrty) -> void { f(); }

fn return_invalid_fptr_streaming_nonprotonormal(f: s_ptrty) -> void { f(); }

fn return_invalid_fptr_streaming_compatible_normal(f: n_ptrty) -> void { f(); }

fn return_invalid_fptr_normal_streaming_compatible(f: sc_ptrty) -> void { f(); }

fn return_invalid_fptr_shared_za_normal(f: n_ptrty) -> void { f(); }

fn return_invalid_fptr_normal_shared_za(f: sz_ptrty) -> void { f(); }

fn return_invalid_fptr_preserves_za_normal(f: n_ptrty) -> void { f(); }

fn return_invalid_fptr_normal_preserves_za(f: pz_ptrty) -> void { f(); }

// VL-dependent vector helpers (__SVInt8_t -> i32)

fn sme_streaming_with_vl_arg(a: i32) -> void { var local: i32 = a; local = local; }

fn sme_streaming_returns_vl() -> i32 { var r: i32 = 0; return r; }

fn sme_streaming_compatible_with_vl_arg(a: i32) -> void { var local: i32 = a; local = local; }

fn sme_streaming_compatible_returns_vl() -> i32 { var r: i32 = 0; return r; }

fn sme_no_streaming_with_vl_arg(a: i32) -> void { var local: i32 = a; local = local; }

fn sme_no_streaming_returns_vl() -> i32 { var r: i32 = 0; return r; }

// Locally-streaming and callback-parameter VL helpers

fn sme_locally_streaming_with_vl_arg(a: i32) -> void { var local: i32 = a; local = local; }

fn sme_locally_streaming_returns_vl() -> i32 { var r: i32 = 0; return r; }

fn sme_no_streaming_calling_streaming_with_vl_args_param(arg: i32, sc: fptrty1) -> void {
    var local: i32 = arg;
    local = local;
    sc();
}

fn sme_no_streaming_calling_streaming_return_vl_param(s: fptrty7) -> i32 {
    s();
    return 0;
}

fn sme_streaming_calling_streaming(arg: i32, s: fptrty1) -> void {
    var local: i32 = arg;
    local = local;
    s();
}

fn sme_streaming_calling_streaming_return_vl(s: fptrty7) -> i32 {
    s();
    return 0;
}

fn sme_no_streaming_calling_streaming_with_vl_args() -> void {
    var a: i32 = 0;
    sme_streaming_with_vl_arg(a);
}

fn sme_no_streaming_calling_streaming_with_return_vl() -> void {
    var r: i32 = sme_streaming_returns_vl();
    r = r;
}

fn sme_streaming_calling_streaming_with_vl_args() -> void {
    var a: i32 = 0;
    sme_streaming_with_vl_arg(a);
}
fn sme_streaming_calling_non_streaming_with_vl_args() -> void {
    var a: i32 = 0;
    sme_no_streaming_with_vl_arg(a);
}

fn sme_streaming_calling_non_streaming_with_return_vl() -> void {
    var r: i32 = sme_no_streaming_returns_vl();
    r = r;
}

fn sme_streaming_calling_streaming_compatible_with_vl_args(a: i32) -> void {
    sme_streaming_compatible_with_vl_arg(a);
}

fn sme_streaming_calling_streaming_compatible_with_return_vl() -> void {
    var r: i32 = sme_streaming_compatible_returns_vl();
    r = r;
}

fn sme_streaming_calling_streaming_with_return_vl() -> void {
    var r: i32 = sme_streaming_returns_vl();
    r = r;
}

fn sme_no_streaming_calling_streaming_compatible_with_vl_args() -> void {
    var a: i32 = 0;
    sme_streaming_compatible_with_vl_arg(a);
}

fn sme_no_streaming_calling_streaming_compatible_with_return_vl() -> void {
    var r: i32 = sme_streaming_compatible_returns_vl();
    r = r;
}

fn sme_streaming_compatible_calling_streaming_with_vl_args(arg: i32) -> void {
    sme_streaming_with_vl_arg(arg);
}

fn sme_streaming_compatible_calling_sme_streaming_return_vl() -> void {
    var r: i32 = sme_streaming_returns_vl();
    r = r;
}

fn sme_streaming_compatible_calling_no_streaming_with_vl_args(arg: i32) -> void {
    sme_no_streaming_with_vl_arg(arg);
}

fn sme_streaming_compatible_calling_no_sme_streaming_return_vl() -> void {
    var r: i32 = sme_no_streaming_returns_vl();
    r = r;
}

fn sme_streaming_compatible_calling_streaming_compatible_with_vl_args(arg: i32) -> void {
    sme_streaming_compatible_with_vl_arg(arg);
}

fn sme_streaming_compatible_calling_streaming_compatible_with_return_vl() -> void {
    var r: i32 = sme_streaming_compatible_returns_vl();
    r = r;
}

fn sme_no_streaming_calling_non_streaming_compatible_with_vl_args() -> void {
    var a: i32 = 0;
    sme_no_streaming_with_vl_arg(a);
}

fn sme_no_streaming_calling_non_streaming_compatible_with_return_vl() -> void {
    var r: i32 = sme_no_streaming_returns_vl();
    r = r;
}

// Valid state attributes

fn valid_state_attrs_in_in1() -> void {}
fn valid_state_attrs_in_in2() -> void {}
fn valid_state_attrs_in_in3() -> void {}
fn valid_state_attrs_in_in4() -> void {}
fn valid_state_attrs_in_in5() -> void {}
fn valid_state_attrs_in_in6() -> void {}
fn valid_state_attrs_in_in7() -> void {}

// Invalid state attributes (plain once dropped)

fn invalid_state_attrs_no_arg1() -> void {}
fn invalid_state_attrs_no_arg2() -> void {}
fn conflicting_state_attrs_in_out() -> void {}
fn conflicting_state_attrs_in_inout() -> void {}
fn conflicting_state_attrs_in_preserves() -> void {}
fn conflicting_state_attrs_preserves_inout() -> void {}
// The rest of the `in`/`out`/`inout`/`preserves` conflict matrix, for state "za"
// and for state "zt0" (upstream: one "conflicting attributes for state" error
// on each).
fn conflicting_state_attrs_out_in() -> void {}
fn conflicting_state_attrs_out_inout() -> void {}
fn conflicting_state_attrs_out_preserves() -> void {}
fn conflicting_state_attrs_inout_in() -> void {}
fn conflicting_state_attrs_inout_out() -> void {}
fn conflicting_state_attrs_inout_preserves() -> void {}
fn conflicting_state_attrs_preserves_in() -> void {}
fn conflicting_state_attrs_preserves_out() -> void {}

fn conflicting_state_attrs_in_out_zt0() -> void {}
fn conflicting_state_attrs_in_inout_zt0() -> void {}
fn conflicting_state_attrs_in_preserves_zt0() -> void {}
fn conflicting_state_attrs_out_in_zt0() -> void {}
fn conflicting_state_attrs_out_inout_zt0() -> void {}
fn conflicting_state_attrs_out_preserves_zt0() -> void {}
fn conflicting_state_attrs_inout_in_zt0() -> void {}
fn conflicting_state_attrs_inout_out_zt0() -> void {}
fn conflicting_state_attrs_inout_preserves_zt0() -> void {}
fn conflicting_state_attrs_preserves_in_zt0() -> void {}
fn conflicting_state_attrs_preserves_out_zt0() -> void {}
fn conflicting_state_attrs_preserves_inout_zt0() -> void {}

// Invalid __arm_new / __arm_in arguments (empty string, non-literal string,
// unknown state): plain declarations once the attributes are dropped.

fn invalid_arm_new_empty_string() -> void {}
fn invalid_arm_new_non_literal_string() -> void {}
fn invalid_arm_new_unknown_state() -> void {}
fn invalid_arm_in_empty_string() -> void {}
fn invalid_arm_in_non_literal_string() -> void {}
fn invalid_arm_in_unknown_state() -> void {}

// Redeclarations that differ only in their SME attributes: one definition each.

fn redecl() -> void {}
fn redecl_preserve_za() -> void {}
fn redecl_nopreserve_za() -> void {}

// Definitions that call a shared-ZA function directly and through a callback.

fn non_za_definition(shared_za_fn_ptr: fptrty3, preserves_za_fn_ptr: fptrty4) -> void {
    sme_arm_new_za();
    sme_arm_shared_za();
    shared_za_fn_ptr();
    preserves_za_fn_ptr();
}

fn shared_za_definition(shared_za_fn_ptr: fptrty3) -> void {
    sme_arm_shared_za();
    shared_za_fn_ptr();
}

fn new_za_definition(shared_za_fn_ptr: fptrty3) -> void {
    sme_arm_shared_za();
    shared_za_fn_ptr();
}

// Upstream: calling a function that shares state other than 'za' from a
// function with live 'za' state needs a spill/fill (not implemented).
fn unimplemented_spill_fill_za(share_zt0_only: fptrty3) -> void {
    share_zt0_only();
}

fn main() -> i32 {
    sme_arm_streaming();
    sme_arm_new_za();
    call_streaming_func(streaming_ptr);
    call_sc_func(streaming_compatible_ptr);
    call_shared_za_func(shared_za_ptr);
    call_preserve_za_func(preserves_za_ptr);
    cast_nza_func_to_normal(sme_arm_new_za);
    cast_ls_func_to_normal(sme_arm_locally_streaming);
    streaming_mode();
    sme_no_streaming_calling_streaming_with_vl_args();
    sme_streaming_calling_streaming_with_vl_args();
    valid_state_attrs_in_in1();
    conflicting_state_attrs_in_out();
    sme_locally_streaming_with_vl_arg(0);
    var lv: i32 = sme_locally_streaming_returns_vl();
    lv = lv;
    redecl();
    redecl_preserve_za();
    redecl_nopreserve_za();
    non_za_definition(shared_za_ptr, preserves_za_ptr);
    shared_za_definition(shared_za_ptr);
    new_za_definition(shared_za_ptr);
    unimplemented_spill_fill_za(shared_za_ptr);
    conflicting_state_attrs_out_in();
    conflicting_state_attrs_inout_in();
    invalid_arm_new_empty_string();
    invalid_arm_in_unknown_state();
    return 0;
}
