// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/931102-2.c
// tags: portable c89 needs-libc
// c-note: Anonymous union/struct get names B102b/U102b; the long align
// c-note: member becomes c_long. Union field accesses are inside
// c-note: unsafe; >>= is sequenced as a shift expression.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct B102b { h: c_short, l: c_short }
union U102b { align: c_long, b: B102b }
fn f(x: i32) -> i32 {
    var num: i32 = 0;
    var reg: U102b = U102b { b: B102b { h: 0, l: 0 } };
    unsafe {
        reg.b.l = x as c_short;
        while ((reg.b.l & (1 as c_short)) == (0 as c_short)) {
            num += 1;
            reg.b.l = ((reg.b.l as i32) >> 1) as c_short;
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
