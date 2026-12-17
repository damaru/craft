// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000113-1.c
// tags: portable c89 needs-libc
// c-note: C bit-field member layout is not modelled; x1/x2/x3 are plain
// c-note: c_uint fields (the values 1,2,3 and sum 5 fit in the declared
// c-note: widths). C tag struct x is renamed X to avoid colliding with
// c-note: foobar's parameter x in SafeC's single namespace.
struct X { x1: c_uint, x2: c_uint, x3: c_uint }
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn foobar(x: i32, y: i32, z: i32) -> void {
    unsafe {
        var a: X = X { x1: x as c_uint, x2: y as c_uint, x3: z as c_uint };
        var b: X = X { x1: x as c_uint, x2: y as c_uint, x3: z as c_uint };
        var c: ptr X = (&b) as ptr X;
        (*c).x3 += (a.x2 - a.x1) * (*c).x2;
        if (a.x1 != 1 || (*c).x3 != 5) {
            abort();
        }
        exit(0);
    }
}
fn main() -> i32 {
    foobar(1, 2, 3);
    return 0;
}
