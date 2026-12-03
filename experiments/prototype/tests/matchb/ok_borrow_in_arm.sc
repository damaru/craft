fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    const c: own(i32) = alloc_own(i32);
    match argc {
        1 => { const b: ref(_, i32) = &c; }
        default => { }
    }
    free(c);
    return 0;
}
