// expect: E300 line 5 col 10
// q: Q124
fn f(t: (ref(_, i32), i32)) -> i32 {
    return match t {
        (x, _) | (_, x) => 0,
    };
}
