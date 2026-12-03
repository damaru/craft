// expect: E001
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    const c: own(i32) = alloc_own(i32);
    const b: ref(_, i32) = &c;
    match argc {
        1 => { free(c); }
        default => { }
    }
    return *b;
}
