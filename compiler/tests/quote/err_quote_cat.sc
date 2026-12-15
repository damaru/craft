// expect: E605 line 12 col 23
type expr = token;

comptime fn bad() -> expr {
    return quote {
        var z: i32 = 1;
        z = 2;
    };
}

fn main() -> void {
    const v: i32 = bad();
}
