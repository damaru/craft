// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/hibug.c
// tags: portable c89
// c-note: K&R definition normalized. The address of the struct
// c-note: parameter cast to int is inside unsafe.

struct foo {
    d: c_short,
    a: i32
}
fn bar(d: c_short, var u: foo) -> i32 {
    u.d = d;
    unsafe {
        return ((&u) as ptr foo) as i32;
    }
}
