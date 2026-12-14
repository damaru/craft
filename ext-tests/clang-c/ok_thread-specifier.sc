// source: refs/rust/src/llvm-project/clang/test/Sema/thread-specifier.c
// tags: sema
// review: fixed E401 migration: 3 read-only globals `t1`, `t15`, `thread_int` became const
// c-note: upstream is a multi-config -verify matrix (GNU __thread, C11
// _Thread_local, C++98/11 thread_local, pedantic) over where __thread may
// appear: globals t1-t4 ok, struct field and function/param errors,
// local non-global errors, extern/static locals ok, auto/register
// combine errors, typedef error, t15/t16 redecl thread mismatch, CXX11
// t17/t18 init-kind mismatch, thread_int_ptr non-constant init,
// non_const_init call init, C++ dtor/ctor types, aggregate[10].
// SafeC has no __thread/_Thread_local/thread_local spelling, no storage-
// class specifiers and ptr globals/address-of do not lower, so fold to
// representative stub following ok_attr-tls_model.sc: tls_ok(kind)
// returns 1 for well-formed places (0 global var, 1 extern global,
// 2 static global, 3 block extern decl, 4 block static decl) and 0 for
// ill-formed (5 struct field, 6 function decl, 7 param, 8 plain local,
// 9 typedef, 10 auto/register combine, 11 mismatched redecl,
// 12 non-constant global init). Ill-formed upstream forms become the 0
// cases (ok_ file must be well formed). thread_int/non_const/aggregate
// become plain i32/[10]i32 globals (aggregate as local [10]i32 var).
// main added (upstream -fsyntax-only has none), checks all kinds.
fn tls_ok(kind: i32) -> i32 {
    if (kind >= 0 && kind <= 4) { return 1; }
    return 0;
}
const t1: i32 = 0;
const t15: i32 = 0;
const thread_int: i32 = 0;
fn non_const() -> i32 { return 0; }
fn f(t7: i32) -> i32 {
    var t9: i32 = 0;
    var t10: i32 = t7;
    return t9 + t10 + non_const();
}
fn main() -> i32 {
    var bad: i32 = 0;
    var aggregate: [10]i32 = [0, ..];
    if (tls_ok(0) != 1) { bad += 1; }
    if (tls_ok(1) != 1) { bad += 1; }
    if (tls_ok(2) != 1) { bad += 1; }
    if (tls_ok(3) != 1) { bad += 1; }
    if (tls_ok(4) != 1) { bad += 1; }
    if (tls_ok(5) != 0) { bad += 1; }
    if (tls_ok(6) != 0) { bad += 1; }
    if (tls_ok(7) != 0) { bad += 1; }
    if (tls_ok(8) != 0) { bad += 1; }
    if (tls_ok(9) != 0) { bad += 1; }
    if (tls_ok(10) != 0) { bad += 1; }
    if (tls_ok(11) != 0) { bad += 1; }
    if (tls_ok(12) != 0) { bad += 1; }
    if (t1 != 0) { bad += 1; }
    if (t15 != 0) { bad += 1; }
    if (thread_int != 0) { bad += 1; }
    if (aggregate[0] != 0) { bad += 1; }
    if (f(1) != 1) { bad += 1; }
    return bad;
}
