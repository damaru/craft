// expect: E300 line 5 col 9
// q: Q124
fn f(p: own(i32)) -> i32 {
    return match p {
        x => x,
    };
}
