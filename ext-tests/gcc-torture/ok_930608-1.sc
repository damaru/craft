// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/930608-1.c
// tags: portable c99 needs-libc
// c-note: the file-scope const array of function pointers becomes a
// c-note: var array holding f; the unspecified () parameter list of
// c-note: (double (*)()) becomes (f64) -> f64 since &f is assigned; f's
// c-note: empty C body returns 0.0 here (only its address is tested).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(a: f64) -> f64 {
    return 0.0;
}
var a_arr: [1](f64) -> f64 = [f];
fn main() -> i32 {
    var p: (f64) -> f64 = f;
    unsafe {
        if (p != a_arr[0]) {
            abort();
        }
    }
    exit(0);
    return 0;
}
