// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr79737-2.c
// tags: portable c89 needs-libc gcc-ext needs-cpp
// c-note: #pragma pack(1) dropped; bit-fields become plain i32 fields
// c-note: (every assigned value fits its C bit-field width, and only the
// c-note: stored field values are compared); the asm volatile memory
// c-note: barrier in main is dropped; global accesses are in unsafe. The
// c-note: C main falls off the end, so an explicit return 0 is added.
struct S { b: i32, c: i32, d: i32, e: i32, f: i32 }
var i: S = S { b: 0, c: 0, d: 0, e: 0, f: 0 };
var j: S = S { b: 0, c: 0, d: 0, e: 0, f: 0 };
extern "C" {
    fn abort() -> void;
}
fn foo() -> void {
    unsafe {
        i.e = 0;
        i.b = 5;
        i.c = 0;
        i.d = -5;
        i.f = 5;
    }
}
fn bar() -> void {
    unsafe {
        j.b = 5;
        j.c = 0;
        j.d = -5;
        j.e = 0;
        j.f = 5;
    }
}
fn main() -> i32 {
    unsafe {
        foo();
        bar();
        if (i.b != j.b || i.c != j.c || i.d != j.d || i.e != j.e || i.f != j.f) {
            abort();
        }
    }
    return 0;
}
