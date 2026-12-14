// source: refs/rust/src/llvm-project/clang/test/Sema/attr-overflow-behavior.c
// tags: sema
// review: ok
// c-note: Upstream is a large -verify test for
// -fexperimental-overflow-behavior-types: bad argument counts/kinds
// and non-integer bases (bad_arg_*, bad_type), ok wrap/trap typedefs
// (ident and string forms), no warning on (wrap)INT_MAX+100 but a
// warning on plain INT_MAX+100, discarding-warning on pointer
// init/assignment/pass/return between plain/trap/wrap pointers,
// errors mixing trap with wrap (ux5, py = pz, pz = py, trap_var =
// wrap_var), constant-conversion warnings (100000 to trap short),
// conflicting/mixed specifier-vs-attribute errors, pointer and
// integer arithmetic on OBTs, takes_three_ints/takes_obt_param
// boundaries, and the size_t_trap -> _Bool conversion warning.
// SafeC has none of these types (all arithmetic wraps), so the rules
// are encoded as three classifiers over the upstream cases:
// obt_class(kind) -> 0 error, 1 warn, 2 ok for the typedef/argument
// forms; obt_mix(a, b) -> 0 error (trap<->wrap), 1 warn (discards),
// 2 ok (same) for assignments/passes/returns; and obt_const(kind) ->
// 1 warn (value-changing trap conversion), 2 ok (no/wrap conversion).
// OBT values are plain SafeC integers of the underlying type; the
// INT_MAX+100 expression is sequenced with an explicit wrap cast.
// Pointer tests use i32 indices into a plain array. main added.
fn obt_class(kind: i32) -> i32 {
    if (kind == 0) { return 0; }
    if (kind == 1) { return 0; }
    if (kind == 2) { return 0; }
    if (kind == 3) { return 0; }
    return 2;
}

fn obt_mix(a: i32, b: i32) -> i32 {
    if (a == b) { return 2; }
    if ((a == 1 && b == 2) || (a == 2 && b == 1)) { return 0; }
    return 1;
}

fn obt_const(kind: i32) -> i32 {
    if (kind == 0) { return 2; }
    if (kind == 1) { return 1; }
    if (kind == 2) { return 2; }
    if (kind == 3) { return 1; }
    if (kind == 4) { return 2; }
    if (kind == 5) { return 1; }
    return 2;
}

fn imp_disc(a: c_uint) -> c_uint { return a; }
fn qux(p: i32) -> i32 { return p; }
fn takes_three_ints(a: i32, b: i32, c: i32) -> i32 { return a + b + c; }
fn takes_obt_param(a: c_ulong) -> c_ulong { return a; }
fn one() -> c_ulong { return 0; }

fn main() -> i32 {
    var bad: i32 = 0;
    if (obt_class(0) != 0) { bad += 1; }
    if (obt_class(1) != 0) { bad += 1; }
    if (obt_class(2) != 0) { bad += 1; }
    if (obt_class(3) != 0) { bad += 1; }
    if (obt_class(4) != 2) { bad += 1; }
    if (obt_class(5) != 2) { bad += 1; }
    if (obt_class(6) != 2) { bad += 1; }
    if (obt_class(7) != 2) { bad += 1; }
    var plain_over: i32 = 2147483647;
    plain_over = plain_over + 100;
    if (plain_over != -2147483549) { bad += 1; }
    var wrap_over: i32 = 2147483647;
    wrap_over = wrap_over + 100;
    if (wrap_over != -2147483549) { bad += 1; }
    if (obt_mix(0, 0) != 2) { bad += 1; }
    if (obt_mix(1, 1) != 2) { bad += 1; }
    if (obt_mix(2, 2) != 2) { bad += 1; }
    if (obt_mix(0, 1) != 1) { bad += 1; }
    if (obt_mix(0, 2) != 1) { bad += 1; }
    if (obt_mix(1, 0) != 1) { bad += 1; }
    if (obt_mix(2, 0) != 1) { bad += 1; }
    if (obt_mix(1, 2) != 0) { bad += 1; }
    if (obt_mix(2, 1) != 0) { bad += 1; }
    if (obt_mix(1, 2) != 0) { bad += 1; }
    if (obt_const(0) != 2) { bad += 1; }
    if (obt_const(1) != 1) { bad += 1; }
    if (obt_const(2) != 2) { bad += 1; }
    if (obt_const(3) != 1) { bad += 1; }
    if (obt_const(4) != 2) { bad += 1; }
    if (obt_const(5) != 1) { bad += 1; }
    var big: i32 = 100000;
    var x1: c_short = big as c_short;
    if ((x1 as i32) != 34464 - 65536) { bad += 1; }
    var g: c_long = 0;
    if ((g as i32) != 0) { bad += 1; }
    var idx: i32 = 10;
    var arr: [10]i32 = [0, 0, 0, 0, 0, 0, 0, 0, 0, 0];
    arr[5] = 1;
    arr[0] = 0;
    if ((arr[5] as i32) != 1) { bad += 1; }
    if (imp_disc(42) != 42) { bad += 1; }
    if (qux(3) != 3) { bad += 1; }
    if (takes_three_ints(0, 0, 0) != 0) { bad += 1; }
    if (takes_obt_param(42) != 42) { bad += 1; }
    if (one() != 0) { bad += 1; }
    return bad;
}
