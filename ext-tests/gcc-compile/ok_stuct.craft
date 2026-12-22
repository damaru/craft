// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/stuct.c
// tags: portable c89 needs-cpp
// c-note: dg line dropped; the #ifndef STACK_SIZE branch is
// c-note: taken by hand (SIZE is 10000000, spelled as an
// c-note: i32 const for the array length). The tag foo is
// c-note: renamed foo_s, globals s/ss are s_g/ss_g, written
// c-note: in unsafe. main falls off the end in C; return 0
// c-note: is added.
const SIZE: i32 = 10000000;
struct foo_s {
    a: i32,
    b: i32,
    c: i32,
    arr: [SIZE]i32
}
var s_g: foo_s = foo_s {};
var ss_g: foo_s = foo_s {};
fn main() -> i32 {
    unsafe {
        s_g.b = 2;
        s_g.c = 3;
        ss_g.b = 2;
        ss_g.c = 3;
    }
    return 0;
}