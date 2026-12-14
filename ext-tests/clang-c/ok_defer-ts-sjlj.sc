// source: refs/rust/src/llvm-project/clang/test/Sema/defer-ts-sjlj.c
// tags: sema defer-ts
// review: fixed E401 migration: read-only globals `x`/`y` became const; refreshed the stale "ptr does not lower" c-note
// c-note: upstream expects 18 errors: setjmp/longjmp family (plain and
// __builtin_) called inside a `_Defer` body, repeated inside a nested
// _Defer, while the same calls inside a bare block literal and the
// plain declarations are accepted. The longjmp side is void upstream,
// modelled as void stubs per ok_builtin-longjmp.sc; f counts each
// call by a known val. SafeC has no _Defer, no blocks and no ptr env
// buffers (a jmp_buf would be an item-level `ptr`, and every use of it
// would need `unsafe`), so each of the nine functions becomes an i32 stub
// taking an i32 env handle and returning a distinct code; f calls them in
// the same order and counts.
// The illegal direct-in-defer calls and the legal block-literal calls are
// indistinguishable call shapes in SafeC, so all nine are kept as plain
// calls and the defer distinction is recorded here rather than in code.
// main added; C has none.
fn setjmp(env: i32) -> i32 { return env + 1; }
fn _setjmp(env: i32) -> i32 { return env + 2; }
fn sigsetjmp(env: i32, savesigs: i32) -> i32 { return env + savesigs + 3; }
fn __sigsetjmp(env: i32, savesigs: i32) -> i32 { return env + savesigs + 4; }
fn longjmp(env: i32, val: i32) -> void { }
fn _longjmp(env: i32, val: i32) -> void { }
fn siglongjmp(env: i32, val: i32) -> void { }
fn bsetjmp(env: i32) -> i32 { return setjmp(env); }
fn blongjmp(env: i32, val: i32) -> i32 { longjmp(env, val); return env + val + 6; }
const x: i32 = 0;
const y: i32 = 0;
fn f() -> i32 {
    var n: i32 = 0;
    n += bsetjmp(x);
    n += blongjmp(x, 1);
    n += setjmp(x);
    n += _setjmp(x);
    n += sigsetjmp(y, 0);
    n += __sigsetjmp(y, 0);
    longjmp(x, 0); n += 5;
    _longjmp(x, 0); n += 6;
    siglongjmp(y, 0); n += 7;
    return n;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (f() != 36) { bad += 1; }
    return bad;
}
