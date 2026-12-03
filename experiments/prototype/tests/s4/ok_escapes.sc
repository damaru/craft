// exit: 0
// spec 5: \x41 \n \t \0 \\ \" are decoded; the lowered literal is ABC, \n, \t, \0, \\, \" (8 bytes).
// run.sh checks the emitted C for the decoded bytes.
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    const s: str = "\x41BC\n\t\0\\\"";
    return 0;
}
