// expect: E002
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    const c: own(i32) = alloc_own(i32);
    match argc {
        1 => { free(c); }
        default => { }
    }
    var x: i32 = *c;
    return x;
}
