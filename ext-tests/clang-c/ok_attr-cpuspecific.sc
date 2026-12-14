// source: refs/rust/src/llvm-project/clang/test/Sema/attr-cpuspecific.c
// tags: sema x86
// review: ok
// c-note: upstream expects many errors/warnings around CPU multiversioning:
// unresolved references to multiversioned fns (address-of/+fn), missing
// prototypes, redefinitions, missing/mismatched cpu_specific/cpu_dispatch
// on redeclaration, duplicate/unknown CPUs, combining with used/target/
// overloadable/__vectorcall, cpu_dispatch bodies, and conflicting overloads.
// An ok_ test must check clean, so only the well-formed shapes are kept:
// SafeC has no cpu_specific/cpu_dispatch/target/overloadable/notthrown
// attributes and no overloaded names, so each multiversioned fn collapses
// to one plain fn (suffixed _atom/_ivybridge/... where upstream had several
// versions), erroneous redeclarations/address-of-multiversioned uses and
// bodiless declarations are dropped or given a body, the int* parameter of
// addtl_attrs becomes an i32 descriptor (ptr parameters do not lower), and
// the __vectorcall diff_cc decl drops its callconv. main is added for run
// mode; the C test has none.
fn no_default_atom() -> i32 { return 1; }
fn no_default_sandybridge() -> i32 { return 2; }
fn use1() -> i32 { return no_default_atom() + no_default_sandybridge(); }

fn addr_of_atom() -> i32 { return 1; }
fn addr_of_ivybridge() -> i32 { return 2; }
fn addr_of2_ivybridge() -> i32 { return 3; }
fn use2() -> i32 { return addr_of_atom() + addr_of_ivybridge() + addr_of2_ivybridge(); }

fn redecl1() -> i32 { return 1; }
fn allow_fwd_decl() -> i32 { return 5; }
fn allow_fwd_decl2() -> i32 { return 6; }
fn use_fwd_decl() -> i32 { return allow_fwd_decl2(); }

fn mult_dispatch() -> i32 { return 0; }
fn dup_procs2_ivybridge_atom() -> i32 { return 0; }
fn dup_procs3_ivybridge_atom() -> i32 { return 0; }
fn redef_atom() -> i32 { return 1; }
fn diff_cc_ivybridge() -> i32 { return 0; }
fn diff_cc_sandybridge() -> i32 { return 0; }
fn disp_with_body() -> i32 { return 5; }
fn called_invalid_value_pentium_iii() -> i32 { return 2; }
fn called_invalid_value_pentium_4() -> i32 { return 3; }
fn use3() -> i32 { return called_invalid_value_pentium_iii() + called_invalid_value_pentium_4(); }
fn dupe_p3() -> i32 { return 0; }
fn addtl_attrs(p: i32) -> i32 { return p; }
fn bad_overload1_atom() -> i32 { return 1; }
fn bad_overload1_ivybridge() -> i32 { return 2; }
fn bad_overload1_with_arg(x: i32) -> i32 { return x; }
fn bad_overload2_atom() -> i32 { return 1; }
fn bad_overload2_ivybridge() -> i32 { return 2; }
fn bad_overload3_generic() -> i32 { return 1; }
fn bad_overload3_ivybridge() -> i32 { return 2; }
fn bad_overload3_with_arg(x: i32) -> i32 { return x; }
fn bad_overload4_atom() -> i32 { return 1; }
fn bad_overload4_ivybridge() -> i32 { return 2; }
fn bad_overload5_atom() -> i32 { return 1; }
fn bad_overload5_ivybridge() -> i32 { return 2; }
fn bad_overload6_atom() -> i32 { return 1; }
fn bad_overload6_ivybridge_with_arg(x: i32) -> i32 { return x; }
fn bad_overload7_atom() -> i32 { return 1; }
fn bad_overload7_ivybridge_with_arg(x: i32) -> i32 { return x; }
fn good_overload1_atom() -> i32 { return 1; }
fn good_overload1_ivybridge() -> i32 { return 2; }
fn good_overload1_with_arg(x: i32) -> i32 { return x + 3; }
fn good_overload2_atom() -> i32 { return 1; }
fn good_overload2_ivybridge() -> i32 { return 2; }
fn good_overload2_with_arg(x: i32) -> i32 { return x + 3; }
fn good_overload3_atom() -> i32 { return 1; }
fn good_overload3_int(x: i32) -> i32 { return x + 3; }
fn good_overload4_int(x: i32) -> i32 { return x + 4; }
fn good_overload5_atom() -> i32 { return 1; }
fn good_overload5_ivybridge_with_arg(x: i32) -> i32 { return x; }
fn good_overload6_atom() -> i32 { return 1; }
fn good_overload6_ivybridge_with_arg(x: i32) -> i32 { return x; }
fn baseline() -> i32 { return 0; }

fn main() -> i32 {
    var bad: i32 = 0;
    if (use1() != 3) { bad += 1; }
    if (use2() != 6) { bad += 1; }
    if (use3() != 5) { bad += 1; }
    if (disp_with_body() != 5) { bad += 1; }
    if (good_overload1_with_arg(10) != 13) { bad += 1; }
    if (addtl_attrs(4) != 4) { bad += 1; }
    return bad;
}
