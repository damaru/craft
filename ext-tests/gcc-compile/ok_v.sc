// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/v.c
// tags: portable c89
// c-note: the p[i] stores are inside unsafe; a return 0 is added
// c-note: at fall-off (implicit int main).
fn main(p: ptr i32) -> i32 {
    var a: i32 = 0;
    unsafe {
        p[1 as usize] = a;
        p[2 as usize] = a;
        a = 123456;
        p[3 as usize] = a;
    }
    return 0;
}
