// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr59413.c
// tags: portable c89 needs-libc gcc-ext
// c-note: uint32_t becomes c_uint. The char d = a conversion
// c-note: goes through c_char, c = d converts back through i32,
// c-note: and b = a == c converts the comparison to i32 0/1.
// c-note: __builtin_abort is abort. var global accesses are in
// c-note: unsafe.
extern "C" {
    fn abort() -> void;
}
var a: c_uint = 0;
var b: i32 = 0;
fn main() -> i32 {
    unsafe {
        var c: c_uint = 0;
        a = (7 as c_uint);
        while (a <= (1 as c_uint)) {
            var dd: c_char = a as c_char;
            c = ((dd as i32) as c_uint);
            b = if (a == c) { 1 } else { 0 };
            a += (1 as c_uint);
        }
        if (a != (7 as c_uint)) {
            abort();
        }
        return 0;
    }
}
