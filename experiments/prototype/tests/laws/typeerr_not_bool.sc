// expect: must be a bool expression
// spec decision 5: a law body is a bool expression; the checker types it like any other expression.
law not_bool over i32 {
    x + 1
}

fn main() -> void {
}
