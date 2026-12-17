// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/arith-1.c
// tags: portable c89 needs-libc
// c-note: ~0U becomes ~(0 as c_uint) in the local allones.
extern "C" {
    fn abort() diverges;
    fn exit(status: c_int) -> void;
}
fn sat_add(i: c_uint) -> c_uint {
    var ret: c_uint = i + 1;
    if (ret < i) {
        ret = i;
    }
    return ret;
}
fn sat_add2(i: c_uint) -> c_uint {
    var ret: c_uint = i + 1;
    if (ret > i) {
        return ret;
    }
    return i;
}
fn sat_add3(i: c_uint) -> c_uint {
    var ret: c_uint = i - 1;
    if (ret > i) {
        ret = i;
    }
    return ret;
}
fn sat_add4(i: c_uint) -> c_uint {
    var ret: c_uint = i - 1;
    if (ret < i) {
        return ret;
    }
    return i;
}
fn main() -> i32 {
    var allones: c_uint = ~(0 as c_uint);
    if (sat_add(allones) != allones) {
        abort();
    }
    if (sat_add2(allones) != allones) {
        abort();
    }
    if (sat_add3(0) != 0) {
        abort();
    }
    if (sat_add4(0) != 0) {
        abort();
    }
    exit(0);
    return 0;
}
