// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/a3.c
// tags: portable c89
// c-note: K&R definition normalized; the function value is cast via
// c-note: its address as ptr void inside unsafe (direct fn-to-int
// c-note: cast is rejected). The bool result is cast back to i32.
fn foo(a: i32) -> i32 {
    for (var i: i32 = 1; i < a; i += 1) {
    }
    var b: i32 = 0;
    unsafe {
        b = ((&foo) as ptr void) as i32;
    }
    var eq: bool = (a & b) == 0;
    return eq as i32;
}
