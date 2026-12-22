// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/950530-1.c
// tags: portable c89
// c-note: pointer subtraction t - s is spelled through usize casts
// c-note: inside unsafe, then divided by 2 as i32.
fn f(s: ptr i32, t: ptr i32) -> i32 {
    var du: usize = 0;
    unsafe {
        du = (t as usize) - (s as usize);
    }
    return (du as i32) / 2;
}
