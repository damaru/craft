// expect: E605 line 10 col 29
comptime fn make_stmt() -> token {
    return quote {
        var k: i32 = 1;
        k = k + 1;
    };
}

fn main() -> void {
    const v: i32 = make_stmt();
}
