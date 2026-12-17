// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr19689.c
// tags: portable c89 needs-libc
// c-note: the anonymous struct with the 29-bit signed field b becomes a
// c-note: named struct with a plain i32 field: the only value stored and
// c-note: read back is -55, which fits the 29-bit signed range, so the
// c-note: plain field is observably identical here (no layout test).
// c-note: The file-scope var f is accessed inside unsafe.
extern "C" {
    fn abort() -> void;
}
struct BF { b: i32 }
var f: BF = BF { b: 0 };
fn foo(j: c_short) -> void {
    unsafe { f.b = j as i32; }
}
fn main() -> i32 {
    foo(-55 as c_short);
    var v: i32 = 0;
    unsafe { v = f.b; }
    if (v != -55) { abort(); }
    return 0;
}
