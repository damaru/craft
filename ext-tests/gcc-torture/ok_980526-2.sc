// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/980526-2.c
// tags: portable c89 needs-libc
// c-note: typedefs dev_t/kdev_t become c_uint aliases; the pointer-to-int
// c-note: polynomial in getname goes through usize and back to ptr c_char
// c-note: in unsafe; sizeof(kdev_t) is spelled sizeof(c_uint); the
// c-note: local error is renamed err_v (error is reserved).
type dev_t = c_uint;
type kdev_t = c_uint;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn to_kdev_t(dev: i32) -> kdev_t {
    var major: i32 = 0;
    var minor: i32 = 0;
    if (sizeof(c_uint) == 16) {
        return dev as kdev_t;
    }
    major = dev >> 8;
    minor = dev & 0xff;
    return ((major << 22) | minor) as kdev_t;
}
fn do_mknod(filename: ptr const c_char, mode: i32, dev: kdev_t) -> void {
    if (dev == (0x15800078 as kdev_t)) {
        exit(0);
    } else {
        abort();
    }
}
fn getname(filename: ptr const c_char) -> ptr c_char {
    var a1: c_uint = 0;
    var a2: c_uint = 0;
    var a3: c_uint = 0;
    var a4: c_uint = 0;
    var a5: c_uint = 0;
    var a6: c_uint = 0;
    var a7: c_uint = 0;
    var a8: c_uint = 0;
    var a9: c_uint = 0;
    unsafe {
        var av: c_uint = (filename as usize) as c_uint;
        a1 = av * 5 + 1;
        a2 = av * 6 + 2;
        a3 = av * 7 + 3;
        a4 = av * 8 + 4;
        a5 = av * 9 + 5;
        a6 = av * 10 + 5;
        a7 = av * 11 + 5;
        a8 = av * 12 + 5;
        a9 = av * 13 + 5;
        return ((a1 * a2 + a3 * a4 + a5 * a6 + a7 * a8 + a9) as usize) as ptr c_char;
    }
}
fn sys_mknod(filename: ptr const c_char, mode: i32, dev: dev_t) -> i32 {
    var err_v: i32 = 0;
    var tmp: ptr const c_char = getname(filename) as ptr const c_char;
    unsafe {
        err_v = (tmp as usize) as i32;
    }
    do_mknod(tmp, mode, to_kdev_t(dev as i32));
    return err_v;
}
fn main() -> i32 {
    var testname: [5]c_char = ['t' as c_char, 'e' as c_char, 's' as c_char, 't' as c_char, 0];
    if (sizeof(i32) != 4) {
        exit(0);
    }
    return sys_mknod((&testname[0]) as ptr const c_char, 1, 0x12345678 as dev_t);
}
