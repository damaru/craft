// source: refs/zig/test/safety/noreturn_returned
// tags: portable zig needs-libc
// c-note: a noreturn extern fn bar() that returns triggers the custom panic "'noreturn' function returned" -> exit(0); modelled with a returning extern stand-in and an explicit check of its return flag, exit(0) on return, exit(1) otherwise, mirroring the custom panic
extern "C" {
    fn bar() -> c_int;
}

fn main() -> i32 {
    var r: c_int = bar();
    if (r != 0) {
        exit(0);
    }
    exit(1);
    return 1;
}

extern "C" {
    fn exit(status: c_int) -> void;
}
