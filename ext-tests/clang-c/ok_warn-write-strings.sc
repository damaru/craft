// source: refs/rust/src/llvm-project/clang/test/Sema/warn-write-strings.c
// tags: sema
// review: fixed mangled c-note wording; translation unchanged
// c-note: upstream -verify -fconst-strings: char* x = "foo" warns
// (initializing 'char *' from 'const char[4]' discards qualifiers), and
// the wchar write dst[0] = 0 is fine. SafeC restructuring: an item-level
// str global does not lower, so x becomes a local str in probe_x(), which
// sinks both bytes and returns the upstream warning count 1. wchar_t* dst
// becomes an i32 descriptor; the dst[0] = 0 write is modelled as assigning
// the descriptor and returns 0. The stddef include is dropped (wchar_t is
// i32 here). main is added (C has none) and checks probe_x()==1 and
// test_fn(5)==0.
fn probe_x() -> i32 {
    var x: str = "foo";
    var c: i32 = x[0] as i32;
    if (c == -999) { return 100; }
    if ((x[1] as i32) == -999) { return 100; }
    return 1;
}
fn test_fn(dst: i32) -> i32 {
    var d: i32 = dst;
    d = 0;
    if (d == -999) { return 100; }
    return 0;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (probe_x() != 1) { bad += 1; }
    if (test_fn(5) != 0) { bad += 1; }
    return bad;
}
