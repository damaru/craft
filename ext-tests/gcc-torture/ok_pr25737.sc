// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr25737.c
// tags: portable c89 needs-libc
// c-note: the unused local q in time_enqueue is dropped. Writing
// c-note: through the parameter pointer goes through a local pointer
// c-note: copy inside unsafe. The var global Timer_Queue is accessed
// c-note: in unsafe blocks. (void *)0 becomes null.
extern "C" {
    fn abort() -> void;
}
struct delay_block { succ: ptr delay_block }
var Timer_Queue: delay_block = delay_block { succ: null };
fn time_enqueue(d: ptr delay_block) -> ptr delay_block {
    var dd: ptr delay_block = d;
    unsafe {
        (*dd).succ = null;
        return Timer_Queue.succ;
    }
}
fn main() -> i32 {
    unsafe {
        Timer_Queue.succ = (&Timer_Queue) as ptr delay_block;
        if (time_enqueue((&Timer_Queue) as ptr delay_block) != null) {
            abort();
        }
    }
    return 0;
}
