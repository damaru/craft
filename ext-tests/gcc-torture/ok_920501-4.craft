// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/920501-4.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the static label-address table {&&x,&&y,&&z} with goto *j[i]
// c-note: becomes a match dispatch on i (out-of-range i returns 0 where
// c-note: C is undefined).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn x(i: i32) -> i32 {
    match (i) {
        0 => { return 2; }
        1 => { return 3; }
        2 => { return 5; }
        default => { return 0; }
    }
}
fn main() -> i32 {
    if (x(0) != 2 || x(1) != 3 || x(2) != 5) {
        abort();
    }
    exit(0);
    return 0;
}
