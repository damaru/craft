// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr79737-1.c
// tags: portable c89 needs-libc gcc-ext needs-cpp
// c-note: #pragma pack(1) dropped; bit-fields become plain i32 fields
// c-note: (every assigned value fits its C bit-field width, and only the
// c-note: stored field values are observed); global accesses in unsafe.
struct S { b: i32, c: i32, d: i32, e: i32, f: i32 }
var i: S = S { b: 0, c: 0, d: 0, e: 0, f: 0 };
var g: i32 = 0;
var j: i32 = 0;
var k: i32 = 0;
var h: S = S { b: 0, c: 0, d: 0, e: 0, f: 0 };
extern "C" {
    fn abort() -> void;
}
fn foo() -> void {
    unsafe {
        j = 0;
        while (j < 6) {
            k = 0;
            j += 1;
        }
        while (k < 3) {
            var m: S = S { b: 5, c: 0, d: -5, e: 9, f: 5 };
            h = m;
            if (g != 0) {
                i = m;
            }
            h.e = 0;
            k += 1;
        }
    }
}
fn main() -> i32 {
    unsafe {
        foo();
        if (h.e != 0) {
            abort();
        }
    }
    return 0;
}
