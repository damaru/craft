// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20001229-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: the #if defined(__alpha__) && defined(__linux__) block (syscall and
// c-note: the constructor trampoline) is dropped; the C99/Linux-alpha
// c-note: configuration is not taken here. char uname[33] = "" is [0, ..];
// c-note: tty[38] = "/dev/" is the byte initialiser [47,100,101,118,47,..]
// c-note: zero-filled to 38. Passing &uname[0]/&tty[0] to char* params is the
// c-note: array decay spelled explicitly.
extern "C" {
    fn exit(code: i32) -> void;
}
fn foo(a: ptr c_char, b: ptr c_char) -> void {
}
fn showinfo() -> void {
    var uname: [33]c_char = [0, ..];
    var tty: [38]c_char = [47, 100, 101, 118, 47, ..];
    foo((&uname[0]) as ptr c_char, (&tty[0]) as ptr c_char);
}
fn main() -> i32 {
    showinfo();
    exit(0);
    return 0;
}
