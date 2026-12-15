// q: Q200
// mode: run
// ISS-176: a variant's `= e` discriminant must reach the emitted C.  Before
// the fix the C enum members were renumbered 0,1, so every cast and the
// `match` below read a wrong value and the program exited 1.
enum E { A = 5, B = 9 }
enum N: i8 { Low = -3, Zero = 0 }

fn classify(v: E) -> u8 {
    return match v {
        E.A => 1,
        E.B => 2,
    };
}

fn low(n: N) -> i32 { return n as i32; }

fn main() -> i32 {
    const b: E = E.B;
    if ((b as i32) != 9) { return 1; }
    if ((b as u8) != 9) { return 2; }
    if (classify(b) != 2) { return 3; }
    if ((E.A as u8) != 5) { return 4; }
    if (low(N.Low) != -3) { return 5; }
    if (low(N.Zero) != 0) { return 6; }
    return 0;
}
