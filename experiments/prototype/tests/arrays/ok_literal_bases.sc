// exit: 36
// G2 / spec 5: 0x 0o 0b and '_' separators reach lowering as plain decimal; 010 is ten, not eight
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    const a: i32 = 0x1_0;
    const b: i32 = 0o1_0;
    const c: i32 = 0b1_0;
    const d: i32 = 1_0;
    const e: i32 = 010;
    return a + b + c + d + e - 10;
}
