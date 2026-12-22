// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr46019.c
// tags: portable c99 needs-libc gcc-ext
// c-note: the ULL constants are built through a u64 helper because
// c-note: large c_ulonglong literals hit the checker literal range;
// c-note: (0x200000000ULL << n) and (0x200 >> n) keep their forms.
extern "C" {
    fn abort() -> void;
}
fn ull(x: u64) -> c_ulonglong {
    return x as c_ulonglong;
}
fn main() -> i32 {
    var l: c_ulonglong = ull(0x40000000000);
    var base: c_ulonglong = ull(0x200000000);
    for (var n: i32 = 0; n < 8; n += 1) {
        var den: c_ulonglong = base << n;
        if (l / den != ((0x200 >> n) as c_ulonglong)) {
            abort();
        }
    }
    return 0;
}
