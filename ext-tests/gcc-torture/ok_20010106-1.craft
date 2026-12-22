// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20010106-1.c
// tags: portable c89 needs-libc
// c-note: switch becomes match on i + 2 (values 0..6) because negative
// c-note: literal patterns trigger spurious E303 unreachable-arm warnings;
// c-note: unreachable return 0 statements are added after abort() (-> void).
extern "C" {
    fn abort() -> void;
    fn exit(code: i32) -> void;
}
fn f(i: i32) -> i32 {
    match (i + 2) {
        0 => { return 33; }
        1 => { return 0; }
        2 => { return 7; }
        3 => { return 4; }
        4 => { return 3; }
        5 => { return 15; }
        6 => { return 9; }
        default => { abort(); return 0; }
    }
    return 0;
}
fn main() -> i32 {
    if (f(-1) != 0) {
        abort();
    }
    exit(0);
    return 0;
}
