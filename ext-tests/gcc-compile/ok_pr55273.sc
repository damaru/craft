// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr55273.c
// tags: portable c89 gcc-ext needs-libc
// c-note: the extern int debug_threads becomes a defined var
// c-note: global (TI-43); __builtin_puts is rewritten as the
// c-include stdio puts. 0x80000000 is built in c_uint and cast
// c-note: to i32 to stay in literal range (TI-06).
use io = cinclude("stdio.h");
var debug_threads: i32 = 0;
extern "C" {
    fn sigsuspend() -> void;
}
fn my_waitpid(var flags: i32, wnohang: i32) -> void {
    var sigmask: i32 = (((32768 as c_uint) * (65536 as c_uint)) as i32);
    while (true) {
        if ((flags & sigmask) != 0) {
            if (wnohang != 0) {
                break;
            }
            var dt: i32 = 0;
            unsafe {
                dt = debug_threads;
            }
            if (dt != 0) {
                var pr: c_int = io.puts("blocking\n");
            }
            sigsuspend();
        }
        flags = flags ^ sigmask;
    }
}
