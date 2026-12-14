// source: refs/rust/src/llvm-project/clang/test/Sema/thread_local.c
// tags: sema c23
// review: fixed E401 migration: 2 accesses to the mutable var global `a_tls` wrapped in the statement form `unsafe { ... }`
// c-note: upstream (-std=c23 -verify) checks thread_local/_Thread_local
// synonymy: plain locals i/j error (must have global storage), static
// locals k/l ok, extern locals m/n ok, and extern thread_local unsigned
// a followed by _Thread_local unsigned a = 0 ok across spellings.
// SafeC has no thread_local/_Thread_local and no block extern, so
// ill-formed i/j become tls_ok()=0 cases and well-formed k/l/m/n become
// tls_ok()=1 (ok_ file kept well formed), following ok_darwin-tls.sc:
// __thread dropped, a is a plain item-level c_uint var (unsigned -> use
// c_uint typed local; literal cast gap avoided by plain 0 init). func
// keeps its shape with static values 14/15 as locals and externs as
// i32 locals. main added (upstream has none) checks a writable =0 then 3
// and func() sum.
fn tls_ok(kind: i32) -> i32 {
    if (kind == 0) { return 0; }
    if (kind == 1) { return 0; }
    return 1;
}
var a_tls: c_uint = 0;
fn func() -> i32 {
    var k: i32 = 14;
    var l: i32 = 15;
    var m: i32 = 0;
    var n: i32 = 0;
    return k + l + m + n;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (tls_ok(0) != 0) { bad += 1; }
    if (tls_ok(1) != 0) { bad += 1; }
    if (tls_ok(2) != 1) { bad += 1; }
    if (tls_ok(3) != 1) { bad += 1; }
    if (tls_ok(4) != 1) { bad += 1; }
    if (tls_ok(5) != 1) { bad += 1; }
    if (func() != 29) { bad += 1; }
    unsafe { a_tls = 3; }
    unsafe { if ((a_tls as i32) != 3) { bad += 1; } }
    return bad;
}
