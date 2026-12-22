// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/cmpsi386.c
// tags: portable c89
// c-note: K&R definition normalised; register is dropped. The for
// c-note: loop condition a >= *p dereferences p on each iteration,
// c-note: so it becomes a while loop reading *p inside unsafe. main
// c-note: passes its int a for the int * parameter in C; the address
// c-note: is taken here to form the pointer. The dg lines are dropped.
fn foo(var a: i32, p: ptr i32) -> void {
    a = 10000000;
    while (true) {
        var cond: bool = false;
        unsafe {
            cond = a >= *p;
        }
        if (!cond) {
            break;
        }
        a -= 1;
    }
}
fn main() -> i32 {
    var a: i32 = 0;
    foo(a, (&a) as ptr i32);
    return 0;
}
