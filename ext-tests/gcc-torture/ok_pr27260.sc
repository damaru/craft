// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr27260.c
// tags: portable c89 needs-libc
// c-note: memset is declared in an extern "C" block (not in c99.sc).
// c-note: buf is a var global; all accesses (including taking its
// c-note: address for memset) are in unsafe blocks. The ternary for
// c-note: the fill byte is sequenced into a local.
extern "C" {
    fn abort() -> void;
    fn memset(dst: ptr void, c: c_int, n: usize) -> ptr void;
}
var buf: [65]c_char = [0, ..];
fn foo(x: i32) -> void {
    var v: c_int = if (x != 2) { 1 } else { 0 };
    unsafe {
        memset((&buf[0]) as ptr void, v, 64 as usize);
    }
}
fn main() -> i32 {
    unsafe {
        buf[64] = 2 as c_char;
        for (var i: i32 = 0; i < 64; i += 1) {
            if (buf[i as usize] != (0 as c_char)) {
                abort();
            }
        }
        foo(0);
        for (var j: i32 = 0; j < 64; j += 1) {
            if (buf[j as usize] != (1 as c_char)) {
                abort();
            }
        }
        foo(2);
        for (var k: i32 = 0; k < 64; k += 1) {
            if (buf[k as usize] != (0 as c_char)) {
                abort();
            }
        }
        if (buf[64] != (2 as c_char)) {
            abort();
        }
    }
    return 0;
}
