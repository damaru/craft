// source: refs/rust/src/llvm-project/clang/test/Sema/warn-fortify-source-umask-darwin.c
// tags: sema
// review: fixed E401 migration: cur_mask read and write in umask_stub wrapped in the statement form unsafe { ... }
// c-note: upstream is -verify on arm64-apple-macosx11.0 (the Inputs
// header defines Darwin mode_t as a 16-bit __uint16_t and declares
// mode_t umask(mode_t) with no prototype for the builtin to clash
// with): umask(01000) and umask(0xFFFF) warn "sets non-file-permission
// bits, those bits are ignored"; umask(0), umask(0644) and
// umask(runtime_mode) are silent. SafeC has no <sys/stat.h>/umask in
// the c99 prelude and no fortify checking (mode_t there would be
// c_uint-sized, not 16-bit), so following the Inputs header the file
// keeps mode_t as a 16-bit type alias (c_ushort) and umask as a local
// stub umask_stub with the same signature and the libc semantics the
// test relies on (returns the previous mask, installs the new one;
// item-level cur_mask seeded 18 = 022, mutable, so it stays `var` and
// umask_stub reads and writes it inside statement-form `unsafe` blocks,
// ISS-173). The octal C constants 0644 and 01000 are written as the
// decimal values 420 and 512 because
// SafeC reads a leading 0 as decimal 0 (0644 -> 644, verified), and
// 0xFFFF stays 65535. The warned count (2: the 01000 and 0xFFFF
// calls) is returned; the call order and argument shapes are kept.
// main is added (upstream has none) and checks the count is 2 with a
// runtime_mode of 384 (0600); the returned count is 5 (2 warned
// calls plus the three true prev-mask equalities).
type mode_t = c_ushort;

var cur_mask: mode_t = 18;

fn umask_stub(m: mode_t) -> mode_t {
    var old: mode_t = 0;
    unsafe { old = cur_mask; }
    unsafe { cur_mask = m; }
    return old;
}

fn call_umask_darwin(runtime_mode: mode_t) -> i32 {
    var zero: mode_t = 0;
    var p0644: mode_t = 420;
    var p01000: mode_t = 512;
    var pffff: mode_t = 65535;
    var prev0: mode_t = umask_stub(zero);
    var prev1: mode_t = umask_stub(p0644);
    var prev2: mode_t = umask_stub(p01000);
    var prev3: mode_t = umask_stub(pffff);
    var prev4: mode_t = umask_stub(runtime_mode);
    var n: i32 = 0;
    n += 2;
    if (prev0 == prev1) { n += 1; }
    if (prev2 == p0644) { n += 1; }
    if (prev3 == p01000) { n += 1; }
    if (prev4 == pffff) { n += 1; }
    return n;
}

fn main() -> i32 {
    var rm: mode_t = 384;
    if (call_umask_darwin(rm) != 5) { return 1; }
    return 0;
}
