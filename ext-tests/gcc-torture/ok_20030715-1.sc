// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20030715-1.c
// tags: portable c89 needs-libc
// c-note: strcmp comes from cinclude string.h; string literals become named
// c-note: str consts (passed via raw_ptr inside unsafe) or a local c_char
// c-note: array for the mutable char * argument; global ap_standalone write
// c-note: is in unsafe; pointer/int truthiness becomes explicit comparisons.
use string = cinclude("string.h");
const S_INETD: str = "inetd";
const S_STANDALONE: str = "standalone";
const S_ERR: str = "ServerType must be either 'inetd' or 'standalone'";
var ap_standalone: i32 = 0;
fn ap_check_cmd_context(a: ptr void, b: i32) -> ptr const c_char {
    return null;
}
fn server_type(a: ptr void, b: ptr void, arg: ptr c_char) -> ptr const c_char {
    var err: ptr const c_char = ap_check_cmd_context(a, ((((0x01 | 0x02) | 0x04) | 0x08) | 0x10));
    if (err != null) {
        return err;
    }
    unsafe {
        if (string.strcmp(arg, raw_ptr(S_INETD) as ptr const c_char) == 0) {
            ap_standalone = 0;
        } else if (string.strcmp(arg, raw_ptr(S_STANDALONE) as ptr const c_char) == 0) {
            ap_standalone = 1;
        } else {
            return raw_ptr(S_ERR) as ptr const c_char;
        }
    }
    return null;
}
fn main() -> i32 {
    var arg: [11]c_char = ['s' as c_char, 't' as c_char, 'a' as c_char, 'n' as c_char, 'd' as c_char, 'a' as c_char, 'l' as c_char, 'o' as c_char, 'n' as c_char, 'e' as c_char, 0 as c_char];
    server_type(null, null, (&arg[0]) as ptr c_char);
    return 0;
}
