// expect: E302 line 6 col 5
// q: Q121 Q117
// A char literal leaves a complement in E302's list:
// "char 0..=96, char 98..=55295, char 57344..=1114111".
fn f(c: char) -> i32 {
    match c {
        'a' => { return 1; }
    };
    return 0;
}
