// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/930429-1.c
// tags: portable c89 needs-libc
// c-note: *p++ is sequenced as read *p then p = p + 1 inside unsafe;
// c-note: the empty string becomes a [1]c_char zero array; the short
// c-note: result is computed in i32 and converted back to c_short.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(p_in: ptr c_char) -> ptr c_char {
    var p: ptr c_char = p_in;
    var x: c_short = 0 as c_short;
    unsafe {
        x = (((*p) as i32) << 16) as c_short;
        p = p + 1;
        return p;
    }
}
fn main() -> i32 {
    var arr: [1]c_char = [0];
    var p: ptr c_char = null;
    unsafe {
        p = (&arr[0]) as ptr c_char;
        if (f(p) != p + 1) {
            abort();
        }
    }
    exit(0);
    return 0;
}
