// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr32355.c
// tags: portable c89
// c-note: Mode is a defined var global (TI-43), read inside
// c-note: unsafe. sizeof(signals)/sizeof(i32) is folded to the
// c-note: element count 14. (sig == 17) assigned to sa_flags is
// c-note: spelled if/else.
struct __sigset_t {
}
struct EMode {
    coredump: c_char
}
var Mode: EMode = EMode { coredump: 0 as c_char };
struct sigaction {
    sa_mask: __sigset_t,
    sa_flags: i32
}
extern "C" {
    fn sigemptyset(s: ptr __sigset_t) -> void;
}
fn doSignalsSetup() -> void {
    const signals: [14]i32 = [1, 2, 3, 4, 6, 8, 11, 13, 14, 15, 10, 12, 17, 7];
    var i: c_uint = 0;
    var sig: c_uint = 0;
    var sa: sigaction = sigaction { sa_mask: __sigset_t { }, sa_flags: 0 };
    while (i < (14 as c_uint)) {
        sig = signals[i as usize] as c_uint;
        var cd: bool = false;
        unsafe {
            cd = Mode.coredump != (0 as c_char);
        }
        if (cd && ((sig == (4 as c_uint)) || (sig == (8 as c_uint)))) {
            i = i + (1 as c_uint);
            continue;
        }
        if (sig == (17 as c_uint)) {
            sa.sa_flags = 1;
        } else {
            sa.sa_flags = 0;
        }
        sigemptyset((&sa.sa_mask) as ptr __sigset_t);
        i = i + (1 as c_uint);
    }
}
