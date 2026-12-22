// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/longlong.c
// tags: portable c89 needs-libc needs-cpp
// c-note: uint64 is c_ulonglong; the file-scope r = b pointer is built
// c-note: in main inside unsafe (a var global cannot be borrowed at item
// c-note: level, E401); reads/writes of the var globals pars/b/r are in
// c-note: unsafe; 0x88000042 is composed from 16-bit chunks because
// c-note: literals above the i32 range are rejected (E313) even cast;
// c-note: sizeof(uint64) is spelled sizeof(c_ulonglong).
type uint64 = c_ulonglong;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
var pars: c_ulong = 0 as c_ulong;
var b: [32]c_ulonglong = [0, ..];
var r: ptr c_ulonglong = null;
fn alpha_ep_extbl_i_eq_0() -> void {
    var rb: c_uint = 0 as c_uint;
    var ra: c_uint = 0 as c_uint;
    var rc: c_uint = 0 as c_uint;
    unsafe {
        rb = ((pars >> 27) & 31) as c_uint;
        ra = ((pars >> 5) & 31) as c_uint;
        rc = ((pars >> 0) & 31) as c_uint;
    }
    if (rc != 31 as c_uint) {
        var temp: c_ulonglong = 0 as c_ulonglong;
        unsafe {
            temp = (r[rb] >> ((r[rb] & 7) << 3)) & (255 as c_ulonglong);
            r[rc] = temp;
        }
    }
}
fn main() -> i32 {
    unsafe {
        r = (&b[0]) as ptr c_ulonglong;
    }
    if (sizeof(c_ulonglong) == 8) {
        unsafe {
            b[17] = 0x303882 as c_ulonglong;
            b[2] = (((0x534f as c_ulonglong) * 65536 + (0x4f4c as c_ulonglong)) * 65536 + (0x494d as c_ulonglong)) * 65536 + (0xa as c_ulonglong);
            pars = (0x8800 as c_ulong) * 65536 + (0x42 as c_ulong);
        }
        alpha_ep_extbl_i_eq_0();
        var bv: c_ulonglong = 0 as c_ulonglong;
        unsafe {
            bv = b[2];
        }
        if (bv != (0x4d as c_ulonglong)) {
            abort();
        }
    }
    exit(0);
    return 0;
}
