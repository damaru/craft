// q: Q151 Q153
// Under --release DEBUG is false: debug_assert and debug_assert_msg neither
// evaluate their condition nor trap.
use a = include(std/assert.sc);

var calls: i32 = 0;

fn once() -> bool {
    unsafe { calls = calls + 1; }
    return true;
}

fn main() -> i32 {
    a.debug_assert(once() && false);
    a.debug_assert_msg(once() && false, "must not run in release");
    unsafe { return calls; }
}
