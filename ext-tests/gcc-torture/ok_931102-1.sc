// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/931102-1.c
// tags: portable c89 needs-libc
// c-note: Anonymous union/struct get names B102/U102. Union field
// c-note: accesses are inside unsafe; >>= is sequenced as a shift.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct B102 { h: c_char, l: c_char }
union U102 { b: B102 }
fn f(x: i32) -> i32 {
    var num: i32 = 0;
    var reg: U102 = U102 { b: B102 { h: 0, l: 0 } };
    unsafe {
        reg.b.l = x as c_char;
        while ((reg.b.l & (1 as c_char)) == (0 as c_char)) {
            num += 1;
            reg.b.l = ((reg.b.l as i32) >> 1) as c_char;
        }
    }
    return num;
}
fn main() -> i32 {
    if (f(2) != 1) {
        abort();
    }
    exit(0);
    return 0;
}
