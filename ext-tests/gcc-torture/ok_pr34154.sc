// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr34154.c
// tags: portable c89 needs-libc
// c-note: the switch with the range case returns 19/20; written as an
// c-note: if against 10^18 and 10^19 - 1, composed from 10^9 chunks
// c-note: because c_ulonglong literals above i32 range are rejected.
extern "C" {
    fn abort() -> void;
}
fn foo(all: c_ulonglong) -> i32 {
    var base: c_ulonglong = (1000000000 as c_ulonglong) * (1000000000 as c_ulonglong);
    var upper: c_ulonglong = base * (10 as c_ulonglong) - (1 as c_ulonglong);
    if (all >= base && all <= upper) {
        return 19;
    }
    return 20;
}
fn main() -> i32 {
    var base: c_ulonglong = (1000000000 as c_ulonglong) * (1000000000 as c_ulonglong);
    if (foo(base) != 19) {
        abort();
    }
    return 0;
}
