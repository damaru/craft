// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/bcopy-1.c
// tags: portable c89 gcc-ext
// c-note: __builtin_bcopy(&then, &past, sizeof(then)) becomes the
// c-note: struct assignment then = past (the whole object is copied);
// c-note: the unused now local is kept with a zero value.
struct timeval {
    tv_sec: i32,
    tv_usec: i32
}
fn capture_next_packet() -> void {
    var past: timeval = timeval { tv_sec: 0, tv_usec: 0 };
    var now: timeval = timeval { tv_sec: 0, tv_usec: 0 };
    var then: timeval = timeval { tv_sec: 0, tv_usec: 0 };
    then = past;
}
