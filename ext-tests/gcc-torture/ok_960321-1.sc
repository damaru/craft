// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/960321-1.c
// tags: portable c89 needs-libc
// c-note: the global char array and its element read are inside
// c-note: unsafe; the c_long index is converted to usize there.
var a: [10]c_char = ['d' as c_char, 'e' as c_char, 'a' as c_char, 'd' as c_char, 'b' as c_char, 'e' as c_char, 'e' as c_char, 'f' as c_char, 0, 0];
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn acc_a(i: c_long) -> c_char {
    unsafe {
        return a[(i - (2000000000 as c_long)) as usize];
    }
}
fn main() -> i32 {
    if (acc_a(2000000000 as c_long) != ('d' as c_char)) {
        abort();
    }
    exit(0);
    return 0;
}
