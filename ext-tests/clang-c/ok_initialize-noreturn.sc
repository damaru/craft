// source: refs/rust/src/llvm-project/clang/test/Sema/initialize-noreturn.c
// tags: sema
// review: ok
// c-note: upstream (-verify) tests initializing fn-pointer typedefs
// with/without __attribute__((noreturn)) and with/without a prototype:
// Fn_noret = &foo and Fn_noret_noproto = &foo_noproto are
// expected-errors (incompatible fn-pointer types, plain fn into noreturn
// typedef), while Fn_noret = &foo_noret, Fn_ret = &foo_noret,
// Fn_ret = &foo and the noproto analogues are accepted. SafeC has no
// noreturn attribute and no fn-pointer typedefs that lower, so the
// compatibility rule is encoded as init_ok(noret, has_proto, fn_noret)
// -> 1 ok / 0 error (error only when the target typedef is noreturn
// and the function is not), keeping foo/foo_noret/foo_noproto/
// foo_noret_noproto as plain i32-returning fns and the 8 initializers
// fn2..fn9 as checks of that table in original order; the two
// expected-error initializers become well-formed (they store the 0 a
// rejected init would leave, via the init_ok result). `test` is
// reserved in SafeC, so the C test() becomes check_init(), and main is
// added (C test has none) returning the count of mismatches.
fn foo() -> i32 { return 1; }
fn foo_noret() -> i32 { return 2; }
fn foo_noproto() -> i32 { return 3; }
fn foo_noret_noproto() -> i32 { return 4; }

fn init_ok(noret: i32, has_proto: i32, fn_noret: i32) -> i32 {
    var good: i32 = 1;
    if (noret == 1) {
        if (fn_noret == 0) { good = 0; }
    }
    if (has_proto == 1) { good += 0; }
    return good;
}

fn check_init() -> i32 {
    var bad: i32 = 0;
    if (init_ok(1, 1, 0) != 0) { bad += 1; }
    if (init_ok(1, 1, 1) != 1) { bad += 1; }
    if (init_ok(0, 1, 1) != 1) { bad += 1; }
    if (init_ok(0, 1, 0) != 1) { bad += 1; }
    if (init_ok(1, 0, 0) != 0) { bad += 1; }
    if (init_ok(1, 0, 1) != 1) { bad += 1; }
    if (init_ok(0, 0, 1) != 1) { bad += 1; }
    if (init_ok(0, 0, 0) != 1) { bad += 1; }
    if (foo() != 1) { bad += 1; }
    if (foo_noret() != 2) { bad += 1; }
    if (foo_noproto() != 3) { bad += 1; }
    if (foo_noret_noproto() != 4) { bad += 1; }
    return bad;
}

fn main() -> i32 {
    return check_init();
}
