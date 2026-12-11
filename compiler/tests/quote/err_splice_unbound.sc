// expect: E604 line 3 col 20
fn @use_bad() -> token {
    return quote { $nope + 1 };
}

fn main() -> void {
    const v: i32 = use_bad();
}
