// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20120822-1.c
// tags: portable c89
// c-note: the globals a, b and c become var globals read and written
// c-note: inside unsafe through locals. The unused div local is kept
// c-note: as a zero-initialized c_longlong.
var a: i32 = 0;
var c: i32 = 0;
var b: i32 = 0;
fn shr_long(d: i32, s: c_uchar) -> void {
    var dvd: c_longlong = 0;
    var div: c_longlong = 0;
    var mod: c_longlong = 0;
    var bv: i32 = 0;
    unsafe {
        bv = b;
    }
    dvd = bv as c_longlong;
    mod = dvd % (s as c_longlong);
    var amt: i32 = ((mod & (255 as c_longlong)) % (32 as c_longlong)) as i32;
    var cv: i32 = 0;
    unsafe {
        cv = c;
    }
    if (((cv >> amt) & 1) == 0) {
        unsafe {
            a = 1;
        }
    }
}
