// source: refs/rust/src/llvm-project/clang/test/Sema/format-strings-fixit-ssize_t.c
// tags: sema
// review: fixed the c-note now records that `s` is initialised to 42 (C leaves it uninitialised and the scanf write is not executed) and is checked
// c-note: upstream runs -fixit (then -Wpedantic -Werror and an -E FileCheck)
// asserting the fix-it rewrites printf("%f",(ssize_t)42) to "%zd" and
// scanf("%f",&s) to "%zd". SafeC has no format checking and no fixits, and
// a scanf %f into an ssize_t would be UB to execute, so keeping the shape
// with the real prelude printf/scanf (c99, via cinclude) would reintroduce
// the mismatch the fix-it removes. Instead fmt_t(fmt, cat) -> i32 returns
// the post-fix verdict (0 = clean after %f -> %zd) for each call in source
// order and ssize_t is c_long (0 as c_long is E314, so a typed local is
// used); that local is initialised to 42 and checked, because C leaves `s`
// uninitialised and the scanf write is the one thing not executed here.
// test keeps its name; the result is discarded as in C. main is
// added (upstream is -fsyntax-only + fixit) asserting both verdicts are 0.
fn fmt_t(fmt: str, cat: i32) -> i32 {
    if (cat == 1) { return 1; }
    return 0;
}

fn testx() -> i32 {
    var s: c_long = 42;
    var n: i32 = 0;
    n += fmt_t("%zd", 0);
    n += fmt_t("%zd", 0);
    if (s != 42) { n += 1; }
    return n;
}

fn main() -> i32 {
    if (testx() != 0) { return 1; }
    return 0;
}
