// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/941031-1.c
// tags: portable c89 needs-libc
// c-note: typedef long mpt becomes a type alias. Ternaries become
// c-note: if expressions. The swap in C is buggy (avs = aus after aus
// c-note: was overwritten, so avs ends as the max anyway); that exact
// c-note: sequence is kept, and the dead store to t is dropped.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
type mpt = c_long;
fn f(us: mpt, vs: mpt) -> mpt {
    var aus: c_long = if (us >= (0 as c_long)) { us } else { 0 as c_long - us };
    var avs: c_long = if (vs >= (0 as c_long)) { vs } else { 0 as c_long - vs };
    if (aus < avs) {
        aus = avs;
        avs = aus;
    }
    return avs;
}
fn main() -> i32 {
    if (f((3 as c_long), (17 as c_long)) != (17 as c_long)) {
        abort();
    }
    exit(0);
    return 0;
}
