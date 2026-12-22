// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20080806-1.c
// tags: portable c89 gcc-ext needs-cpp needs-libc
// c-note: STACK_SIZE is not defined in a plain translation, so the
// c-note: #else branch BYTES 65400 is folded by hand as the array
// c-note: length literal; the dg stack_size option is dropped.
// c-note: memcpy comes from cinclude string.h instead of the extern
// c-note: declaration. gl2 is a var global read inside unsafe. The
// c-note: pointer difference p2 - bf - 6 is done with usize casts
// c-note: inside unsafe. sizeof (short) is sizeof(c_short).
use st = cinclude("string.h");
var gl2: i32 = 0;
fn f1() -> void {
    var bf: [65400]c_uchar = [0, ..];
    for (var i2: i32 = 0; i2 < 3; i2 += 1) {
        var p2: ptr c_uchar = null;
        var p3: ptr void = null;
        var bfptr: ptr c_uchar = null;
        unsafe {
            p2 = (&bf[0 as usize]) as ptr c_uchar;
            bfptr = p2;
            p2 = p2 + sizeof(c_short);
        }
        for (var ctf2: c_ushort = 0; ctf2 < 3; ctf2 += 1) {
            if (ctf2 == (1 as c_ushort)) {
                var of: c_ushort = 0;
                var ofp: ptr c_ushort = null;
                var mp: ptr const void = null;
                unsafe {
                    of = (((p2 as usize) - (bfptr as usize) - 6) as c_ushort);
                    ofp = (&of) as ptr c_ushort;
                    mp = ofp as ptr const void;
                }
                st.memcpy(p3, mp, sizeof(c_short));
            }
            var gv: i32 = 0;
            unsafe {
                gv = gl2;
            }
            if (gv == 1) {
                unsafe {
                    p2 = p2 + 3;
                }
            }
        }
    }
}
