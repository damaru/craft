// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr58570.c
// tags: portable c89 needs-libc gcc-ext
// c-note: #pragma pack(1) and the 15/29-bit bit-fields become
// c-note: plain i32 fields (the only stored value, 1, fits both
// c-note: fields); layout itself is not observed beyond that
// c-note: round-trip. __builtin_abort is abort. var global
// c-note: accesses are in unsafe.
extern "C" {
    fn abort() -> void;
}
struct S { f0: i32, f1: i32 }
var e: i32 = 1;
var i: i32 = 0;
var d: [6]S = [S { f0: 0, f1: 0 }, ..];
fn main() -> i32 {
    unsafe {
        if (e != 0) {
            d[i as usize].f0 = 1;
            d[i as usize].f1 = 1;
        }
        if (d[0].f1 != 1) {
            abort();
        }
        return 0;
    }
}
