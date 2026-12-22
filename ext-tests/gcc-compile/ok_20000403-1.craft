// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20000403-1.c
// tags: portable c89
// c-note: dg option -std=gnu89 dropped. K&R parameter normalized.
// c-note: sysctl is undeclared in C; declared in an extern block with a
// c-note: signature matching the call's argument shapes. len-- in the
// c-note: for condition is sequenced as a while loop. uname falls off
// c-note: the end in C; a return 0 is added.
struct utsname {
    sysname: [32]c_char,
    version: [32]c_char
}
extern "C" {
    fn sysctl(name: ptr i32, namelen: c_uint, oldp: ptr void, oldlenp: ptr c_long, newp: ptr void, newlen: usize) -> i32;
}
fn uname(name: ptr utsname) -> i32 {
    var mib: [2]i32 = [0, 0];
    var rval: i32 = 0;
    var len: c_long = 0;
    var p: ptr c_char = null;
    var oerrno: i32 = 0;
    var oldp: ptr void = null;
    unsafe {
        oldp = (&(*name).sysname[0]) as ptr void;
        p = (&(*name).version[0]) as ptr c_char;
    }
    var newp: ptr void = null;
    var newlen: usize = 0;
    var sc: i32 = sysctl((&mib[0]) as ptr i32, 2 as c_uint, oldp, (&len) as ptr c_long, newp, newlen);
    if (sc == -1) {
    }
    while (len != 0) {
        len -= 1;
        unsafe {
            *p = ' ' as c_char;
            p = p + 1;
        }
    }
    return 0;
}
