// mode: run
// exit: 1
// q: Q121
// Negative literal match arms must retain their sign and must not collide
// with their positive counterparts to produce spurious E303 warnings.
fn f(i: i32) -> i32 {
    match i {
        -2 => { return 1; }
        -1 => { return 2; }
        0 => { return 3; }
        1 => { return 4; }
        2 => { return 5; }
        3 => { return 6; }
        4 => { return 7; }
        default => { return 0; }
    }
}

fn main() -> i32 { return f(-2); }
