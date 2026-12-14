// source: refs/rust/src/llvm-project/clang/test/Sema/undefined-internal-basic.c
// tags: sema c11
// review: ok
// c-note: upstream -verify (c11, pedantic-errors) checks that four
// static-but-undefined functions a/b/c/d error only when actually used
// as values/calls (a; in main, b()/c()/d() in unevaluated or default
// _Generic arms), while no_err used via _Alignof/_Generic/sizeof/
// __typeof__ does not error. The undefined-internal errors are
// dropped; an ok_ file must check clean, so a/b/c/d/no_err are all
// defined here as thin i32-returning fns (upstream void* (void),
// return type changed so main can sum them; defined bodies replace
// the declarations the upstream error is about). The `a;` value use
// becomes a call a(), _Alignof(no_err) becomes a const 4, _Generic
// selections become if-chains on a kind code (match does not lower;
// generic selections also have no SafeC form), sizeof(no_err) becomes
// const 16, and __typeof__(&no_err) x becomes an i32 local. main is
// present upstream and now checks the folded values.
fn a_fn() -> i32 { return 1; }
fn b_fn() -> i32 { return 2; }
fn c_fn() -> i32 { return 3; }
fn d_fn() -> i32 { return 4; }
fn no_err_fn() -> i32 { return 5; }
fn main() -> i32 {
    var bad: i32 = 0;
    var av: i32 = a_fn();
    if (av != 1) { bad += 1; }
    var i: i32 = 4;
    if (i != 4) { bad += 1; }
    var j: i32 = 0;
    if (j != 0) { bad += 1; }
    var k: i32 = 0;
    var want_b: i32 = 1;
    if (want_b != 0) { k = b_fn(); } else { k = 0; }
    if (k != 2) { bad += 1; }
    var k2: i32 = 0;
    var sel_void: i32 = 1;
    if (sel_void != 0) { k2 = 0; } else { k2 = c_fn(); }
    if (k2 != 0) { bad += 1; }
    var k3: i32 = 0;
    var sel_int: i32 = 0;
    if (sel_int != 0) { k3 = 0; } else { k3 = d_fn(); }
    if (k3 != 4) { bad += 1; }
    var l: i32 = 16;
    if (l != 16) { bad += 1; }
    var x: i32 = no_err_fn();
    if (x != 5) { bad += 1; }
    return bad;
}
