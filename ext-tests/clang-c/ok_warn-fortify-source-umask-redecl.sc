// source: refs/rust/src/llvm-project/clang/test/Sema/warn-fortify-source-umask-redecl.c
// tags: sema
// review: ok
// c-note: upstream is -verify: a user declaration `extern int umask(int)`
// (plain int, not the historical unsigned spelling) is still recognised
// by builtin name as the libc umask, so the fortify check warns on
// umask(0xFFFF) (bits outside 0o777, i.e. 0177000) but not on
// umask(0644). SafeC gaps: a declaration without a body gets a trivial
// body returning its argument, octal literals keep their C spelling
// after the leading 0 (0644 -> 0o644), the fortify warning has no
// SafeC spelling so warn_umask() reproduces its condition (any bit
// outside 0o777 set: (mask & ~511) != 0) and returns 1, and each
// argument is a typed local so no literal cast is needed (literal
// casts like `0 as c_uint` are E314; mixed int arithmetic is E300).
// call_user_umask() keeps its shape with the two upstream calls and
// returns the warning count. main is added (upstream has none) and
// checks the count is 1.
fn umask(mask: i32) -> i32 { return mask; }
fn warn_umask(mask: i32) -> i32 {
    var perms: i32 = 511;
    var extra: i32 = mask & ~perms;
    if (extra != 0) { return 1; }
    return 0;
}
fn call_user_umask() -> i32 {
    var n: i32 = 0;
    var a0: i32 = 0o644;
    var r0: i32 = umask(a0);
    if (warn_umask(a0) != 0) { n += 1; }
    var a1: i32 = 0xFFFF;
    var r1: i32 = umask(a1);
    if (warn_umask(a1) != 0) { n += 1; }
    var sink: i32 = r0 + r1;
    if (sink == 0) { n += 100; }
    return n;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (call_user_umask() != 1) { bad += 1; }
    if (warn_umask(420) != 0) { bad += 1; }
    if (warn_umask(65535) != 1) { bad += 1; }
    return bad;
}
