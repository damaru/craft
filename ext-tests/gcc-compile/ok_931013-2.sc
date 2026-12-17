// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/931013-2.c
// tags: portable c89
// c-note: K&R definition normalised (Z is a var ptr c_ushort because
// c-note: the body steps it). Pointer pre/post increments are
// c-note: sequenced explicitly, all inside unsafe; inv is declared
// c-note: extern (c_ushort argument, i32 return). Unary minus on a
// c_ushort value is spelled (0 - (v as i32)) as c_ushort. The
// c-note: implicit-int return gains a return 0.
extern "C" {
    fn inv(x: c_ushort) -> i32;
}
fn f(var Z: ptr c_ushort) -> i32 {
    var t1: c_ushort = 0;
    var t2: c_ushort = 0;
    var t3: c_ushort = 0;
    var T: [48]c_ushort = [0, ..];
    var p: ptr c_ushort = null;
    unsafe {
        p = ((&T[0]) as ptr c_ushort) + 48;
    }
    var j: i32 = 0;
    for (j = 1; j < 8; j += 1) {
        var v: c_ushort = 0;
        unsafe {
            t1 = *Z;
            Z = Z + 1;
        }
        unsafe {
            v = *Z;
            Z = Z + 1;
            p = p - 1;
            *p = v;
        }
        unsafe {
            p = p - 1;
            *p = t1;
        }
        unsafe {
            v = *Z;
            Z = Z + 1;
        }
        t1 = inv(v) as c_ushort;
        unsafe {
            v = *Z;
            Z = Z + 1;
        }
        t2 = (0 - (v as i32)) as c_ushort;
        unsafe {
            v = *Z;
            Z = Z + 1;
        }
        t3 = (0 - (v as i32)) as c_ushort;
        unsafe {
            v = *Z;
            Z = Z + 1;
        }
        var iv: c_ushort = inv(v) as c_ushort;
        unsafe {
            p = p - 1;
            *p = iv;
        }
        unsafe {
            p = p - 1;
            *p = t2;
        }
        unsafe {
            p = p - 1;
            *p = t3;
        }
        unsafe {
            p = p - 1;
            *p = t1;
        }
    }
    return 0;
}
