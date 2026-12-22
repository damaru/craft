// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr78856.c
// tags: portable c89 needs-libc
// c-note: uninitialised h is zero-initialised; while (1) becomes
// c-note: while (true); the ternary in the d assignment is sequenced with
// c-note: temporaries; all global accesses are in unsafe.
var a: i32 = 0;
var b: i32 = 0;
var c: i32 = 0;
var d: i32 = 0;
var e: i32 = 0;
var f: [3]i32 = [0, 0, 0];
extern "C" {
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    unsafe {
        while (d != 0) {
            while (true) {
            }
        }
        var g: i32 = 0;
        var h: i32 = 0;
        var i1: i32 = 0;
        while (g < 21) {
            var j: i32 = 1;
            h = 0;
            while (h < 3) {
                f[h] = 1;
                h += 1;
            }
            while (j < 10) {
                var tv: i32 = 0;
                if (b == 0) {
                    tv = c;
                }
                d = (((i1 != 0) && (tv != 0)) as i32);
                i1 = 1;
                if (g != 0) {
                    a = e;
                }
                j += 1;
            }
            g += 9;
        }
        exit(0);
    }
    return 0;
}
