// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr37102.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the noinline attribute is dropped. The loop counter is
// c-note: i32 instead of unsigned int (the values 1..4 are the
// c-note: same), and the shifts are multiplications by 2. The
// c-note: file-scope var globals a, b, c are accessed inside unsafe.
extern "C" {
    fn abort() -> void;
}
var a: c_uint = 0 as c_uint;
var b: c_uint = 1 as c_uint;
var c: c_uint = 0 as c_uint;
fn foo(x: i32) -> void {
    if (x != 5) {
        abort();
    }
}
fn main() -> i32 {
    var e: c_uint = 0 as c_uint;
    for (var d: i32 = 1; d < 5; d += 1) {
        var cv: c_uint = 0 as c_uint;
        unsafe {
            cv = c;
        }
        if (cv != (0 as c_uint)) {
            unsafe {
                a = b;
            }
        }
    }
    unsafe {
        a = b;
    }
    var av: c_uint = 0 as c_uint;
    unsafe {
        av = a;
    }
    e = av * (2 as c_uint);
    if (e != (0 as c_uint)) {
        e = (e * (2 as c_uint)) ^ (1 as c_uint);
    }
    foo(e as i32);
    return 0;
}
