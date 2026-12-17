// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/930930-2.c
// tags: portable c89 needs-libc
// c-note: volatile on the second union's members is dropped (no SafeC
// c-note: volatile); union field writes and reads are inside unsafe;
// c-note: the ternary becomes if/else.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
union Doubleword { d: f64, u: [2]c_ulong }
union DoublewordVol { d: f64, u: [2]c_long }
fn test_endianness() -> i32 {
    var dw: Doubleword = Doubleword { d: 0.0 };
    unsafe {
        dw.d = 10.0;
        if (dw.u[0] != (0 as c_ulong)) {
            return 1;
        }
        return 0;
    }
}
fn test_endianness_vol() -> i32 {
    var dw: DoublewordVol = DoublewordVol { d: 0.0 };
    unsafe {
        dw.d = 10.0;
        if (dw.u[0] != (0 as c_long)) {
            return 1;
        }
        return 0;
    }
}
fn main() -> i32 {
    var ra: i32 = test_endianness();
    var rb: i32 = test_endianness_vol();
    if (ra != rb) {
        abort();
    }
    exit(0);
    return 0;
}
