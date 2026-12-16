// q: Q153
// The trap macros evaluate their condition exactly once, in order, and a
// holding assertion continues.
use a = include(std/assert.sc);

var calls: i32 = 0;

fn bump(n: i32) -> bool {
    unsafe { calls = calls + 1; }
    return n > 0;
}

fn main() -> i32 {
    a.assert(bump(1));
    a.assert_msg(bump(1), "must hold");
    a.debug_assert(bump(1));
    a.debug_assert_msg(bump(1), "debug must hold");
    if a.DEBUG_ASSERTIONS {
        unsafe { return calls - 4; }
    }
    unsafe { return calls - 2; }
}
