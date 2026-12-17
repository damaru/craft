// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr72771.c
// tags: portable c89
// c-note: fn2 and fn3 are extern C declarations because forward
// c-note: prototypes are rejected as definitions. The label and goto
// c-note: are kept inside unsafe. *d = g widens g to f32. The empty
// c-note: for step loops are sequenced with the step in the body.
// c-note: All globals are accessed inside unsafe.
extern "C" {
    fn fn2() -> void;
    fn fn3(x: c_ulong) -> void;
}
var a: c_schar = 0;
var b: i32 = 0;
var c: i32 = 0;
var e: i32 = 0;
var f: i32 = 0;
var d: ptr f32 = null;
fn fn1() -> void {
    unsafe {
        var g: c_ushort = 0 as c_ushort;
        lbl_986: ;
        while (true) {
            c = 0;
            while (c <= 2) {
                *d = (g as f32);
                fn2();
                if (e != 0) {
                    goto lbl_986;
                }
            }
            g = (2 as c_ushort);
            while ((g as c_short) >= (0 as c_short)) {
                while (b != 0) {
                    fn3(45360 as c_ulong);
                    f = 0;
                    while (a >= (0 as c_schar)) {
                        a = ((a - (1 as c_schar)) as c_schar);
                    }
                }
                g = ((g - (1 as c_ushort)) as c_ushort);
            }
        }
    }
}
