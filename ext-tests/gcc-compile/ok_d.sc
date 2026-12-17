// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/d.c
// tags: portable c89
// c-note: K&R definition normalised (char * -> ptr c_char, long long
// c-note: unsigned -> c_ulonglong). The *str++ steps are sequenced:
// c-note: each character is read and str advanced by one inside unsafe,
// c-note: and the '0' subtraction is done in i32 before converting to
// c-note: c_ulonglong. acc = acc * 10 + d uses the literal 10. The for(;;)
// c-note: loop becomes while (true) with the null-character break.
fn str2llu(var str: ptr c_char) -> c_ulonglong {
    var acc: c_ulonglong = 0;
    var b: c_longlong = 10;
    var ch: c_char = 0;
    unsafe {
        ch = *str;
        str = str + 1;
    }
    acc = ((ch as i32) - ('0' as i32)) as c_ulonglong;
    while (true) {
        var d: c_char = 0;
        unsafe {
            d = *str;
            str = str + 1;
        }
        if ((d as i32) == 0) {
            break;
        }
        var dv: i32 = (d as i32) - ('0' as i32);
        acc = (acc * (10 as c_ulonglong)) + (dv as c_ulonglong);
    }
    return acc;
}
