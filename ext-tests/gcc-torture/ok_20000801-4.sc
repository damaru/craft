// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000801-4.c
// tags: portable c89 needs-libc
// c-note: char s[2] = "" is the zero-filled byte array [0, ..]; char s[] = "x"
// c-note: is [120, 0]. Taking the array element address and writing the global
// c-note: t are inside unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(code: i32) -> void;
}
var t: ptr c_char = null;
fn foo() -> i32 {
    var s: [2]c_char = [0, ..];
    return (s[1] == 0) as i32;
}
fn main() -> i32 {
    {
        var s: [2]c_char = [120, 0];
        unsafe {
            t = (&s[0]) as ptr c_char;
        }
    }
    if (foo() != 0) {
        exit(0);
    } else {
        abort();
    }
    return 0;
}
