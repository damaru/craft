// source: refs/c-testsuite/tests/single-exec/00217.c
// tags: portable c89
// review: ok
// run: data = "0123-5678"
// c-note: t[] = "012345678" becomes the 10-byte array of the character
// codes with the terminating zero; data = t is raw_ptr(t); the write
// *(unsigned*)(data + r) += a - b casts the pointer to ptr c_uint and
// stores the wrapped difference, since a - b is 5 - 12 in c_ulonglong and
// truncates to c_uint; a needs as c_ulonglong because c_uint and
// c_ulonglong do not mix; the escaped quotes stay as in C
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
var t: [10]c_char = [48, 49, 50, 51, 52, 53, 54, 55, 56, 0];
fn main() -> i32 { unsafe {
    var data: ptr c_char = raw_ptr(t);
    var r: c_ulonglong = 4;
    var a: c_uint = 5;
    var b: c_ulonglong = 12;
    var pu: ptr c_uint = (data + (r as usize)) as ptr c_uint;
    var v: c_uint = ((*pu) as c_ulonglong + ((a as c_ulonglong) - b)) as c_uint;
    *pu = v;
    var r1: c_int = printf("data = \"%s\"\n", data as ptr const c_char);
    return 0;
} }