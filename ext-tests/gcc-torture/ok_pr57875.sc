// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr57875.c
// tags: portable c89 needs-libc
// c-note: e[0] &= f ^= 0 is sequenced f first, then the char
// c-note: AND-assignment, with an explicit conversion to c_char.
// c-note: var global accesses are in unsafe.
extern "C" {
    fn abort() -> void;
}
var a: [1]i32 = [0];
var b: i32 = 0;
var c: i32 = 0;
var d: i32 = 0;
var f: i32 = 0;
var i: i32 = 0;
var e: [1]c_char = [0];
fn main() -> i32 {
    unsafe {
        while (i < 1) {
            if (d == 0) {
                if (c == 0) {
                    f = 2;
                }
                f = f ^ 0;
                e[0] = (e[0] & (f as c_char)) as c_char;
            }
            i += 1;
        }
        var idx: i32 = ((e[0] as i32) >> 1) & 1;
        b = a[idx as usize];
        if (b != 0) {
            abort();
        }
        return 0;
    }
}
