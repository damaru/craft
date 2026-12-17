// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr82564.c
// tags: portable c99 gcc-ext
// c-note: the VLA struct member char v[t] with t = 8 is concretized to
// c-note: [8]c_char at file scope (no local types or VLAs in SafeC), and
// c-note: the GNU nested function f returning b is inlined as a = b;
// c-note: the noinline attribute is dropped.
struct B_s {
    v: [8]c_char
}
fn main() -> i32 {
    var t: i32 = 8;
    var a: B_s = B_s { v: [0, ..] };
    var b: B_s = B_s { v: [0, ..] };
    for (var i: i32 = 0; i < 8; i += 1) {
        b.v[i as usize] = i as c_char;
    }
    a = b;
    return 0;
}
