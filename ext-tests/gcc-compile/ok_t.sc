// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/t.c
// tags: portable c89 needs-cpp
// c-note: #define B 95 becomes a const; K&R definitions normalized
// c-note: (the unused b parameter is kept); the p[i] stores are
// c-note: inside unsafe.
const B: i32 = 95;
fn foo(a: c_uint, b: c_uint, p: ptr i32) -> void {
    unsafe {
        p[1 as usize] = (a % (B as c_uint)) as i32;
        p[0 as usize] = (a / (B as c_uint)) as i32;
    }
}
fn bar(a: c_uint, b: c_uint, p: ptr i32) -> void {
    unsafe {
        p[0 as usize] = (a / (B as c_uint)) as i32;
        p[1 as usize] = (a % (B as c_uint)) as i32;
    }
}
