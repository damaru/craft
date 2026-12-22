// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/930222-1.c
// tags: portable c89
// c-note: the typedef becomes struct T_s; the local double f is
// c-note: renamed f_val (it would shadow the function name).
// c-note: Field reads through the pointers are inside unsafe and
// c-note: the nested ternary return is sequenced as if/else.
struct T_s {
    i: c_long,
    f: f64
}
extern "C" {
    fn g(p: ptr T_s) -> c_int;
}
fn f(n1: ptr T_s, n2: ptr T_s) -> i32 {
    if (g(n2) != 0) {
        var a: c_long = 0;
        var b: c_long = 0;
        unsafe {
            a = (*n1).i;
            b = (*n2).i;
        }
        return (a - b) as i32;
    } else {
        var f_val: f64 = 0.0;
        unsafe {
            f_val = (*n1).f - (((*n2).i) as f64);
        }
        if (f_val == 0.0) {
            return 0;
        }
        if (f_val > 0.0) {
            return 1;
        }
        return -1;
    }
}
