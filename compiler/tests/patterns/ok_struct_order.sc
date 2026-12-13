// q: Q29 Q121
// A struct pattern binds by name, and the exhaustiveness matrix works over
// the *declared* field order: a pattern written in another order, or with
// `..`, used to line its sub-patterns up with the wrong field types and be
// reported non-exhaustive with every arm unreachable.
struct Q { x: u8, y: bool }
struct P { a: u8, b: i32 }

fn reordered(q: Q) -> i32 {
    return match q {
        Q { y: true, x: _ } => 1,
        Q { y: false, x: _ } => 0,
    };
}

fn abbreviated(q: Q) -> i32 {
    return match q {
        Q { y: true, .. } => 1,
        Q { y: false, .. } => 0,
    };
}

fn literal_in_second_field(q: Q) -> i32 {
    return match q {
        Q { y: true, x: 200 } => 1,
        Q { x: 200, y: false } => 2,
        Q { x: _, y: _ } => 0,
    };
}

fn two_fields_different_types(p: P) -> i32 {
    return match p {
        P { b: 1, a: 200 } => 1,
        P { b: _, a: _ } => 0,
    };
}
