// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/struct-cpy-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((aligned(8))) on the termios field is dropped
// c-note: (the test only stores and reads the four uint fields, no
// c-note: layout/size assertion); the static globals are var globals
// c-note: accessed inside unsafe.
struct termios { a: c_uint, b: c_uint, c: c_uint, d: c_uint, pad: [28]c_uchar }
struct tty_driver { pad1: [38]c_uchar, t: termios }
var zero_t: termios = termios { a: 0 as c_uint, b: 0 as c_uint, c: 0 as c_uint, d: 0 as c_uint, pad: [0 as c_uchar, ..] };
var pty: tty_driver = tty_driver { pad1: [0 as c_uchar, ..], t: termios { a: 0 as c_uint, b: 0 as c_uint, c: 0 as c_uint, d: 0 as c_uint, pad: [0 as c_uchar, ..] } };
extern "C" {
    fn abort() -> void;
}
fn ini() -> void {
    unsafe {
        pty.t = zero_t;
        pty.t.a = 1 as c_uint;
        pty.t.b = 2 as c_uint;
        pty.t.c = 3 as c_uint;
        pty.t.d = 4 as c_uint;
    }
}
fn main() -> i32 {
    ini();
    unsafe {
        if (pty.t.a != (1 as c_uint) || pty.t.b != (2 as c_uint) || pty.t.c != (3 as c_uint) || pty.t.d != (4 as c_uint)) {
            abort();
        }
    }
    return 0;
}
