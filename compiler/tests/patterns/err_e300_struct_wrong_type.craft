// expect: E300 line 11 col 9
// q: Q29
// Two structs with the same field names and different types: a struct
// pattern names the type it destructures, so matching B's value against A's
// pattern is E300 rather than a silent check of A's fields against B.
struct A { x: i32 }
struct B { x: bool }

fn f(b: B) -> i32 {
    return match b {
        A { x } => 1,
    };
}
