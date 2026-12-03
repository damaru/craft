// expect: ok
// R4-20 (Q33, 13.3): fgetc is a C99 standard name; its header declares it, so no conflicting prototype is emitted
unsafe fn fgetc(f: ptr void) -> i32;
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    return argc - 1;
}
