// CM-H1, mutual form: neither macro is recursive on its own, but `ping`'s
// quote calls `pong` and `pong`'s quote calls `ping`, so the expansion of one
// is the expansion of the other.  The tree's depth and fuel are shared, so it
// stops with E600 at the call that closed the cycle instead of exhausting the
// C stack.
// expect: E600 line 13
// q: Q4
comptime fn ping(n: expr) -> expr {
    return quote { pong($n) };
}

comptime fn pong(n: expr) -> expr {
    return quote { ping($n) };
}

fn main() -> i32 {
    return ping(1);
}
