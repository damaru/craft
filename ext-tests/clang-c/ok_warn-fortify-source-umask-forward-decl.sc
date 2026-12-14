// source: refs/rust/src/llvm-project/clang/test/Sema/warn-fortify-source-umask-forward-decl.c
// tags: sema
// review: ok
// c-note: upstream is -verify (x86_64-linux): a user forward declaration
// `mode_t umask(mode_t)` (typedef unsigned mode_t, no <sys/stat.h>) is still
// recognised by builtin name, so the fortify check warns exactly when a
// constant argument sets bits outside the file-permission bits 0o777:
// umask(01000) and umask(0xFFFF) warn, umask(0) and umask(0644) do not, and
// umask(runtime_mode) stays silent because the argument is not a constant.
// SafeC gaps: octal literals keep their C spelling after the leading 0
// (0644 -> 0o644, 01000 -> 0o1000), a declaration without a body gets a
// trivial body returning its argument, the fortify warning itself has no
// SafeC spelling so warn_umask() reproduces its condition (any bit
// outside 0o777 set: (mask & ~0o777) != 0) and returns 1, literal casts
// to c_uint are E314 so each argument is a typed mode_t local, and
// mixed-mode arithmetic is E300 so the mask test converts through a
// typed local. call_user_umask() keeps the five upstream calls (with the
// runtime_mode call passing a variable, so it cannot warn) and returns
// the warning count. main is added (upstream has none) itself avoiding
// the guard r < 0 on unsigned values.
type mode_t = c_uint;
fn umask(mask: mode_t) -> mode_t { return mask; }
fn warn_umask(mask: mode_t) -> i32 {
    var perms: mode_t = 0o777;
    var extra: mode_t = mask & ~perms;
    if (extra != 0) { return 1; }
    return 0;
}
fn call_user_umask(runtime_mode: mode_t) -> i32 {
    var n: i32 = 0;
    var a0: mode_t = 0;
    var r0: mode_t = umask(a0);
    if (warn_umask(a0) != 0) { n += 1; }
    var a1: mode_t = 0o644;
    var r1: mode_t = umask(a1);
    if (warn_umask(a1) != 0) { n += 1; }
    var a2: mode_t = 0o1000;
    var r2: mode_t = umask(a2);
    if (warn_umask(a2) != 0) { n += 1; }
    var a3: mode_t = 0xFFFF;
    var r3: mode_t = umask(a3);
    if (warn_umask(a3) != 0) { n += 1; }
    var r4: mode_t = umask(runtime_mode);
    var sink: mode_t = r0 + r1 + r2 + r3 + r4;
    var top: mode_t = 1;
    var top_bit: mode_t = top << 31;
    if (sink == top_bit) { n += 100; }
    return n;
}
fn main() -> i32 {
    var bad: i32 = 0;
    var runtime_mode: mode_t = 0xFFFF;
    if (call_user_umask(0) != 2) { bad += 1; }
    if (call_user_umask(runtime_mode) != 2) { bad += 1; }
    if (warn_umask(runtime_mode) != 1) { bad += 1; }
    return bad;
}
