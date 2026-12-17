// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20080820-1.c
// tags: portable c89
// c-note: the extern volatile jiffies is given var storage; the
// c-note: volatile qualifier is dropped and the (&jiffies) cast is
// c-note: formed inside unsafe, where the increment through it
// c-note: happens.
var jiffies: c_ulong = 0;
fn do_timer() -> void {
    var jp: ptr c_ulong = null;
    unsafe {
        jp = (&jiffies) as ptr c_ulong;
        *jp = *jp + 1;
    }
}
