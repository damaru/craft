fn f(c: char) -> i32 {
    match c {
        'a'..='z' => { return 1; }
        default => { return 0; }
    };
    return 2;
}
