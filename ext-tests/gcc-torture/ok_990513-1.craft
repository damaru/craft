// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/990513-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: memset comes from cinclude string.h; sizeof(BM_tab) is the
// c-note: type form sizeof([256]i32); octal 0400 is 256; *--BM_tab
// c-note: stores are sequenced as decrement then store, in unsafe.
use cs = cinclude("string.h");
extern "C" {
    fn abort() -> void;
}
fn foo(var BM_tab: ptr i32, j: i32) -> void {
    var BM_tab_base: ptr i32 = BM_tab;
    unsafe {
        BM_tab = BM_tab + 256;
        while (BM_tab_base != BM_tab) {
            BM_tab = BM_tab - 1;
            *BM_tab = j;
            BM_tab = BM_tab - 1;
            *BM_tab = j;
            BM_tab = BM_tab - 1;
            *BM_tab = j;
            BM_tab = BM_tab - 1;
            *BM_tab = j;
        }
    }
}
fn main() -> i32 {
    var BM_tab: [256]i32 = [0, ..];
    unsafe {
        cs.memset((&BM_tab[0]) as ptr void, 0, sizeof([256]i32));
        foo((&BM_tab[0]) as ptr i32, 6);
    }
    if (BM_tab[0] != 6) {
        abort();
    }
    return 0;
}
