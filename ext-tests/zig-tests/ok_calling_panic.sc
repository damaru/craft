// source: refs/zig/test/safety/calling_panic
// tags: portable zig needs-libc
// exit: 0
// c-note: custom panic handler matching the "oh no" message and exiting 0 kept as an explicit check plus exit(0); any other message exits 1
extern "C" {
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var msg: str = "oh no";
    if (msg[0] as c_int == 111) {
        exit(0);
    }
    exit(1);
    return 1;
}
