// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/jumptab.c
// tags: portable c89
// c-note: the K&R definition gets explicit i32 types; the switch becomes a
// c-note: match with break as the end of the arm. b is zero-initialized
// c-note: because C leaves it indeterminate when a is outside 0..5.
fn jumptab(a: i32) -> i32 {
    var b: i32 = 0;
    match (a) {
        0 => { b = 6; }
        1 => { b = 5; }
        2 => { b = 4; }
        3 => { b = 3; }
        4 => { b = 2; }
        5 => { b = 1; }
        default => { }
    }
    return b;
}
