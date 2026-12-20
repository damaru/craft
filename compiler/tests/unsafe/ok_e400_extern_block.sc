// mode: run
// q: Q65
// R6-14 (spec §13.3): an `extern "C"` block declares foreign functions; each
// is unsafe to call and is called from an `unsafe` block.
extern "C" {
    fn getpid() -> i32;
    fn getppid() -> i32;
}

fn main() -> i32 {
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
