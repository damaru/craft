// ok: the argument form of main with argc and argv
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    const n: u64 = argv.len;
    var i: u64 = 0;
    var last: ptr u8 = argv[0];
    while i < n {
        last = argv[i];
        i += 1;
    }
    if argc < 0 {
        return 1;
    }
    return 0;
}
