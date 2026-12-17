// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/acc2.c
// tags: portable c89 needs-libc
// c-note: *array read and array + 1 are inside unsafe; array is a var
// c-note: parameter because it is stepped; __DBL_MAX__ is spelled as the
// c-note: f64 maximum literal.
extern "C" {
    fn abort() diverges;
    fn exit(status: c_int) -> void;
}
fn func(var array: ptr const f64) -> f64 {
    var d: f64 = 0.0;
    unsafe {
        d = *array;
        array = array + 1;
    }
    if (d == 1.0) {
        return d;
    }
    return d * func(array);
}
fn main() -> i32 {
    var values: [4]f64 = [1.7976931348623157e308, 2.0, 0.5, 1.0];
    if (func((&values[0]) as ptr const f64) != 1.7976931348623157e308) {
        abort();
    }
    exit(0);
    return 0;
}
