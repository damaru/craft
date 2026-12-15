// err_splice.sc: a stmt quote spliced where an expression is required (E2d).

comptime fn make_stmt() -> token {
    return quote {
        var k: i32 = 1;
        k = k + 1;
    };
}

fn main() -> void {
    const v: i32 = make_stmt();
}
