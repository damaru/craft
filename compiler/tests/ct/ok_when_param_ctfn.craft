// Parameter-dependent `when` inside a `comptime fn` evaluates at call time (ISS-651).
// mode: run
// exit: 0
// q: Q3 Q20 Q21

comptime fn pick(n: i32) -> i32 {
    when (n > 0) {
        return 42;
    } else when (n == 0) {
        return 0;
    } else {
        return -7;
    }
}

fn main() -> i32 {
    const a: i32 = pick(3);
    const b: i32 = pick(0);
    const c: i32 = pick(-5);
    if (a != 42) { return 1; }
    if (b != 0) { return 2; }
    if (c != -7) { return 3; }
    0
}
