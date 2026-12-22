// q: Q200
// mode: run
// ISS-207: an enum declared `: T` lowers to `typedef T' E;` with literal
// discriminant constants, not to a C `enum` (which is int-sized and rejects
// out-of-int members).  The layout model and the emitter agree on the width:
// sizeof of the enum is T's, and a `match` over it still lowers to a switch on
// the typed values.  A no-`:T` enum whose discriminants fit C `int` keeps the
// old representation.
enum A: i8 { X = -3, Y = 5 }
enum B: u16 { P = 1000, Q = 2000 }
enum C: i64 { M = -1, N = 5000000000 }
enum D { One = 1, Two = 2 }

fn pick_a(a: A) -> i32 {
    return match a {
        A.X => -1,
        A.Y => 1,
    };
}

fn pick_d(d: D) -> i32 {
    return match d {
        D.One => 10,
        D.Two => 20,
    };
}

fn main() -> i32 {
    if (sizeof(A) as i32) != 1 { return 1; }
    if (sizeof(B) as i32) != 2 { return 2; }
    if (sizeof(C) as i32) != 8 { return 3; }
    if ((A.X as i32) != -3) { return 4; }
    if ((B.Q as i32) != 2000) { return 5; }
    if (pick_a(A.Y) != 1) { return 6; }
    if (pick_a(A.X) != -1) { return 7; }
    if (pick_d(D.Two) != 20) { return 8; }
    var big: i64 = C.N as i64;
    if big != 5000000000 { return 9; }
    if (C.M as i64) != -1 { return 10; }
    return 0;
}
