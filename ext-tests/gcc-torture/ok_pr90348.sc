// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr90348.c
// tags: portable c89 needs-libc gcc-ext
// c-note: noipa dropped; *ptr assignment in set_one and the reads
// c-note: in check_zero go through local pointer copies inside
// c-note: unsafe (a ptr parameter cannot be a deref target).
extern "C" {
    fn abort() -> void;
}
fn set_one(ptr: ptr c_uchar) -> void {
    var pp: ptr c_uchar = ptr;
    unsafe {
        *pp = 1 as c_uchar;
    }
}
fn check_zero(inn: ptr const c_uchar, len: c_uint) -> void {
    var ip: ptr const c_uchar = inn;
    for (var i: c_uint = 0 as c_uint; i < len; i += 1 as c_uint) {
        var ch: c_uchar = 0 as c_uchar;
        unsafe {
            ch = ip[i];
        }
        if (ch != (0 as c_uchar)) {
            abort();
        }
    }
}
fn set_one_on_stack() -> void {
    var buf: [1]c_uchar = [0];
    set_one((&buf[0]) as ptr c_uchar);
}
fn main() -> i32 {
    for (var i: i32 = 0; i <= 4; i += 1) {
        var inn: [4]c_uchar = [0, ..];
        for (var j: i32 = 0; j < i; j += 1) {
            inn[j] = 0 as c_uchar;
            set_one_on_stack();
        }
        check_zero((&inn[0]) as ptr const c_uchar, i as c_uint);
    }
    return 0;
}
