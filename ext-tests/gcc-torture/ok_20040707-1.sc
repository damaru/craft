// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20040707-1.c
// tags: portable c89 needs-libc
// c-note: struct s is renamed ss because a struct tag and a variable of
// c-note: the same name collide in SafeC; the static locals s1/s2 become
// c-note: a file-scope var (never read elsewhere) and a main local. The
// c-note: s1 = s store to the var global is inside unsafe.
struct ss { c1: c_char, c2: c_char }
var gs1: ss = ss { c1: 0 as c_char, c2: 0 as c_char };
extern "C" {
    fn exit(status: c_int) -> void;
}
fn foo(x: ss) -> void {
    unsafe {
        gs1 = x;
    }
}
fn main() -> i32 {
    var s2: ss = ss { c1: 0 as c_char, c2: 0 as c_char };
    foo(s2);
    exit(0);
    return 0;
}
