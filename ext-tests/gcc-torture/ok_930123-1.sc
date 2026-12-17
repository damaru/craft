// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/930123-1.c
// tags: portable c89 needs-libc
// c-note: uninitialised locals s, c and x are zero-initialised; the
// c-note: assignment-in-index and comma expressions in a[c = 0] = ... ? :
// c-note: are sequenced explicitly; char a[] = "c" is a [2]c_char array.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(xp: ptr i32) -> void {
    var x: ptr i32 = xp;
    unsafe {
        *x = 0;
    }
}
fn main() -> i32 {
    var s: i32 = 0;
    var c: i32 = 0;
    var x: i32 = 0;
    var a: [2]c_char = ['c' as c_char, 0];
    f((&s) as ptr i32);
    c = 0;
    if (s == 0) {
        x = 1;
        a[c as usize] = 'a' as c_char;
    } else {
        x = 2;
        a[c as usize] = 'b' as c_char;
    }
    if (a[c as usize] != 'a' as c_char) {
        abort();
    }
    exit(0);
    return 0;
}
