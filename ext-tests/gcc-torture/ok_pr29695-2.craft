// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr29695-2.c
// tags: portable c89 needs-libc
// c-note: like pr29695-1, constants above i32 max are composed from
// c-note: 16-bit chunks (E313). The large globals c/d get their
// c-note: composed values in main inside unsafe (their item
// c-note: initialisers are 0). All other var global accesses are in
// c-note: unsafe blocks.
extern "C" {
    fn abort() -> void;
}
var ga: i32 = 128;
var gb: c_uchar = (128 as i32) as c_uchar;
var gc: c_longlong = 0;
var gd: c_uint = 0;
fn f1() -> i32 {
    unsafe {
        if ((ga & 128) != 0) {
            return 128;
        }
        return 0;
    }
}
fn f2() -> i32 {
    unsafe {
        if (((gb as i32) & 128) != 0) {
            return 128;
        }
        return 0;
    }
}
fn f3() -> i32 {
    unsafe {
        if (((gb as i32) & 128) != 0) {
            return 896;
        }
        return 0;
    }
}
fn f4() -> i32 {
    unsafe {
        if (((gb as i32) & 128) != 0) {
            return -128;
        }
        return 0;
    }
}
fn f5() -> c_longlong {
    var m: c_longlong = (32768 as c_longlong) * (65536 as c_longlong);
    unsafe {
        if ((gc & m) != 0) {
            return m;
        }
        return 0;
    }
}
fn f6() -> c_longlong {
    var m: c_longlong = (32768 as c_longlong) * (65536 as c_longlong);
    unsafe {
        if ((((gd) as c_longlong) & m) != 0) {
            return m;
        }
        return 0;
    }
}
fn f7() -> c_longlong {
    var m: c_longlong = ((((3 as c_longlong) * (65536 as c_longlong)) + (32768 as c_longlong)) * (65536 as c_longlong));
    unsafe {
        if ((((gd) as c_longlong) & m) != 0) {
            return m;
        }
        return 0;
    }
}
fn f8() -> c_longlong {
    var m: c_longlong = (32768 as c_longlong) * (65536 as c_longlong);
    unsafe {
        if ((((gd) as c_longlong) & m) != 0) {
            return 0 as c_longlong - m;
        }
        return 0;
    }
}
fn main() -> i32 {
    var p31: c_longlong = (32768 as c_longlong) * (65536 as c_longlong);
    var p38: c_longlong = ((((3 as c_longlong) * (65536 as c_longlong)) + (32768 as c_longlong)) * (65536 as c_longlong));
    var n31: c_longlong = 0 as c_longlong - p31;
    unsafe {
        gc = p31;
        gd = ((32768 as u32) * (65536 as u32)) as c_uint;
    }
    var ch: i32 = ((128 as i32) as c_schar) as i32;
    var iw: i32 = (((32768 as u32) * (65536 as u32)) as c_uint) as i32;
    if (ch != -128 || iw != (0 - 2147483647 - 1)) {
        return 0;
    }
    if (f1() != 128) { abort(); }
    if (f2() != 128) { abort(); }
    if (f3() != 896) { abort(); }
    if (f4() != -128) { abort(); }
    if (f5() != p31) { abort(); }
    if (f6() != p31) { abort(); }
    if (f7() != p38) { abort(); }
    if (f8() != n31) { abort(); }
    return 0;
}
