// source: refs/rust/src/llvm-project/clang/test/Sema/warn-fortify-source-umask-not-builtin.c
// tags: sema
// review: ok
// c-note: upstream expects NO diagnostics (expected-no-diagnostics, C
// and C++ runs): declarations that are not the POSIX umask keep a zero
// builtin id, so the fortify check is skipped even for out-of-range
// constants -- the file-local `static int umask(int)` here, and (in the
// C++ run) a user-namespace umask without C language linkage. SafeC
// gaps: there is no static/internal-linkage spelling and no namespace
// or extern "C" linkage to drop in, so the discriminator becomes an
// explicit argument: warn_umask(mask, is_builtin) reproduces the
// upstream condition (warn iff is_builtin != 0 and a constant sets
// bits outside 0o777, i.e. (mask & ~511) != 0 -- constant-ness is
// modelled by passing a constant at each call site, as upstream does),
// the file-local umask is kept as plain fn umask_local() (the C++
// namespace block has no SafeC spelling at all and drops), `(void)`
// casts drop, and the mode_t mask is a typed c_uint local because
// literal casts like `0 as c_uint` are E314 and mixed-mode arithmetic
// is E300. call_static_umask() keeps its shape: it returns the
// warning count for the static umask(0xFFFF) call, which must stay 0.
// main is added (upstream has none) and checks the count is 0, plus
// the builtin side (is_builtin=1) that upstream's sibling tests warn on.
fn umask_local(mask: i32) -> i32 { return mask; }
fn warn_umask(mask: i32, is_builtin: i32) -> i32 {
    if (is_builtin == 0) { return 0; }
    var perms: i32 = 511;
    var extra: i32 = mask & ~perms;
    if (extra != 0) { return 1; }
    return 0;
}
fn call_static_umask() -> i32 {
    var n: i32 = 0;
    var arg: i32 = 0xFFFF;
    var r: i32 = umask_local(arg);
    if (warn_umask(arg, 0) != 0) { n += 1; }
    if (r + arg < 0) { return -1; }
    return n;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (call_static_umask() != 0) { bad += 1; }
    if (warn_umask(65535, 0) != 0) { bad += 1; }
    if (warn_umask(65535, 1) != 1) { bad += 1; }
    if (warn_umask(420, 1) != 0) { bad += 1; }
    var v: i32 = 0o644;
    if (v != 420) { bad += 1; }
    if (warn_umask(v, 1) != 0) { bad += 1; }
    return bad;
}
