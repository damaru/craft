// expect: E311 line 8
// q: Q100
// ISS-172: a `null` argument to a parameter that is not a pointer cannot be
// typed; it is E311 at the argument, not an internal error.
fn h(x: i32) -> void { }

fn main() -> i32 {
    h(null);
    return 0;
}
