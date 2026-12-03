fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    const c: own(i32) = alloc_own(i32);
    var r: i32 = 0;
    match argc {
        1 => { r = 1; }
        2 => { r = 2; }
        default => { r = 3; }
    }
    free(c);
    return r;
}
