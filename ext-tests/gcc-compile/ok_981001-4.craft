// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/981001-4.c
// tags: portable c89 gcc-ext needs-cpp
// c-note: token pasting P(PREFIX, init) with empty PREFIX is init.
// c-note: The GNU omitted-middle ?: in ONCE is sequenced as an if.
// c-note: The static local memo becomes a file-scope var so it keeps
// c-note: its persistence; accesses are inside unsafe.
extern "C" {
    fn init() -> i32;
}
var memo_val: i32 = 0;
fn fun() -> i32 {
    var m: i32 = 0;
    unsafe {
        m = memo_val;
    }
    if (m != 0) {
        return m;
    }
    var v: i32 = init();
    unsafe {
        memo_val = v;
    }
    return v;
}
