// expect: E300 line 6
// expect: E300 line 7
// q: Q66 Q117
fn f(c: c_char) -> i32 {
    return match c {
        'a' => 1,
        'b' => 2,
        default => 0,
    };
}
