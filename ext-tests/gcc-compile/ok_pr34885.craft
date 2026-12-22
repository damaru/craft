// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr34885.c
// tags: portable c89 gcc-ext
// c-note: the __transparent_union__ typedef __CONST_SOCKADDR_ARG is
// c-note: dropped: the argument is a plain pointer to the (incomplete,
// c-note: here empty) struct sockaddr. sendto is defined before send
// c-note: (no forward declarations).
struct sockaddr { }
extern "C" {
    fn _pure_socketcall(to: ptr const sockaddr) -> i32;
}
fn sendto(to: ptr const sockaddr) -> i32 {
    return _pure_socketcall(to);
}
fn send() -> i32 {
    var p: ptr const sockaddr = null;
    return sendto(p);
}
