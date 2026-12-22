// expect: E311 line 7
// q: Q83
// ISS-170: a hole in the cast target with no context to fill it is E311; with
// the literal operand typed it would otherwise reach hir_verify_core as a
// non-ground type and abort.
fn main() -> i32 {
    var q: ptr _ = (1 as ptr _);
    return 0;
}
