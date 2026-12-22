// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr85169.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the vector_size(64) char typedef V is rewritten as a
// c-note: [64]c_char array; foo takes the array element pointer and
// c-note: writes element 63 inside unsafe. noipa dropped.
extern "C" {
    fn abort() -> void;
}
fn foo(p: ptr c_char) -> void {
    var pp: ptr c_char = p;
    unsafe {
        pp[63] = 1 as c_char;
    }
}
fn main() -> i32 {
    var v: [64]c_char = [0, ..];
    foo((&v[0]) as ptr c_char);
    for (var i: i32 = 0; i < 64; i += 1) {
        if (v[i] != (if (i == 63) { 1 as c_char } else { 0 as c_char })) {
            abort();
        }
    }
    return 0;
}
