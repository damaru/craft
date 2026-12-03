// R6-14 (spec 13.3): an extern block declares foreign functions; each is unsafe to call
extern "libc" {
    fn getpid() -> i32;
    fn getppid() -> i32;
}

fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    var ok: i32 = 0;
    unsafe {
        if getpid() > 0 {
            ok = ok + 1;
        }
        if getppid() >= 0 {
            ok = ok + 1;
        }
    }
    return 2 - ok;
}
