// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20031216-1.c
// tags: portable c89 needs-libc
// c-note: the L suffixes are dropped and the long constants are written
// c-note: as c_ulong values (154 and 10158080 fit the checked range).
extern "C" {
    fn abort() -> void;
}
fn DisplayNumber(v: c_ulong) -> void {
    if (v != (154 as c_ulong)) {
        abort();
    }
}
fn ReadNumber() -> c_ulong {
    return 10158080 as c_ulong;
}
fn main() -> i32 {
    var tmp: c_ulong = (ReadNumber() & (16711680 as c_ulong)) >> (16 as c_ulong);
    DisplayNumber(tmp);
    return 0;
}
