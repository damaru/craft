// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr82192.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__ dropped; the 13-bit bit-field becomes a plain
// c-note: c_uint field masked with 8191 (only the stored value is
// c-note: observed); the __INT_MAX__ guard is resolved by hand (false
// c-note: here); constants above i32 max are composed from 16-bit
// c-note: chunks (E313) and ~0xdee27af8U is computed in u32 then
// c-note: zero-extended, as in C; globals are in unsafe.
struct S { m: c_uint }
var b: S = S { m: 0 as c_uint };
const a: c_ulonglong = ((((38365 as c_ulonglong) * (65536 as c_ulonglong) + (15753 as c_ulonglong)) * (65536 as c_ulonglong) + (28532 as c_ulonglong)) * (65536 as c_ulonglong) + (8930 as c_ulonglong));
extern "C" {
    fn abort() -> void;
}
fn foo() -> void {
    unsafe {
        var masku: u32 = ((57058 as u32) * (65536 as u32) + (31480 as u32));
        var masked: c_ulonglong = a & ((~masku) as c_ulonglong);
        var orv: c_ulonglong = ((((25678 as c_ulonglong) * (65536 as c_ulonglong) + (61078 as c_ulonglong)) * (65536 as c_ulonglong) + (26482 as c_ulonglong)) * (65536 as c_ulonglong) + (15351 as c_ulonglong)) | masked;
        var amt: c_ulonglong = orv - ((((25678 as c_ulonglong) * (65536 as c_ulonglong) + (61078 as c_ulonglong)) * (65536 as c_ulonglong) + (26486 as c_ulonglong)) * (65536 as c_ulonglong) + (15320 as c_ulonglong));
        var res: c_uint = (a as c_uint) >> (amt as i32);
        b.m = res & (8191 as c_uint);
    }
}
fn main() -> i32 {
    unsafe {
        foo();
        if (b.m != 0 as c_uint) {
            abort();
        }
    }
    return 0;
}
