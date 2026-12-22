// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20081103-1.c
// tags: portable c99 needs-libc gcc-ext
// c-note: __builtin_memcpy/__builtin_memcmp rewritten as byte loops;
// c-note: __builtin_abort becomes abort. Global A reads are in unsafe.
struct S { c: c_char, arr: [4]c_char, f: f32 }
var A: [4]c_char = ['1' as c_char, '2' as c_char, '3' as c_char, '4' as c_char];
extern "C" {
    fn abort() -> void;
}
fn foo(s: S) -> void {
    unsafe {
        var i: usize = 0;
        while (i < 4 as usize) {
            if (s.arr[i] != A[i]) {
                abort();
            }
            i += 1;
        }
    }
    return;
}
fn main() -> i32 {
    var s: S = S { c: 0 as c_char, arr: [0 as c_char, ..], f: 0.0 };
    unsafe {
        var i: usize = 0;
        while (i < 4 as usize) {
            s.arr[i] = A[i];
            i += 1;
        }
    }
    foo(s);
    return 0;
}
