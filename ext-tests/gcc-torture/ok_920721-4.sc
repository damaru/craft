// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/920721-4.c
// tags: portable c89 gcc-ext needs-libc
// c-note: Computed goto (goto *do_switch(num) over &&label values) is
// c-note: rewritten as a plain match returning the same codes; the
// c-note: nested helper is dropped. try is renamed tryf (reserved).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

fn tryf(num: i32) -> i32 {
    match (num) {
        1 => { return 1; }
        2 => { return 2; }
        3 => { return 3; }
        4 => { return 4; }
        5 => { return 5; }
        6 => { return 6; }
        default => { return -1; }
    }
}
fn main() -> i32 {
    var i: i32 = 1;
    while (i <= 6) {
        if (tryf(i) != i) { abort(); }
        i += 1;
    }
    exit(0);
    return 0;
}
