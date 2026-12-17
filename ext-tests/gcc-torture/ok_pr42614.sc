// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr42614.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_abs on a 0/1 boolean int and on a null-or-not
// c-note: pointer is rewritten as the plain nonzero/boolean tests
// c-note: (abs of 0/1 is itself); __attribute__((noinline)) is
// c-note: dropped. malloc comes from cinclude stdlib.h and its
// c-note: cast is in unsafe. The free(table_p) call is dropped
// c-note: (cinclude free rejects ptr void and an extern free would
// c-note: collide with the prelude name; dropping it has no effect
// c-note: on the checks). The c_uchar loop counter is kept as an
// c-note: i32 counter bounded by 1 (only one iteration runs).
extern "C" {
    fn abort() -> void;
}
use libc = cinclude("stdlib.h");
struct TEntry_s {
    num: c_uchar
}
struct TTable_s {
    data: [2]TEntry_s
}
fn init() -> ptr TTable_s {
    var tp: ptr TTable_s = null;
    unsafe {
        tp = libc.malloc(sizeof(TTable_s)) as ptr TTable_s;
    }
    return tp;
}
fn inlined_wrong(entry_p: ptr TEntry_s, flag: i32) -> void {
    var ep: ptr TEntry_s = entry_p;
    unsafe {
        (*ep).num = 0;
    }
    if (flag == 0) {
        abort();
    }
    var idx: i32 = 0;
    while (idx < 1) {
        unsafe {
            (*ep).num = ((*ep).num as i32 + 1) as c_uchar;
        }
        idx += 1;
    }
    var nv: i32 = 0;
    unsafe {
        nv = (*ep).num as i32;
    }
    if (nv == 0) {
        abort();
    }
}
fn expect_func(a: i32, b: ptr c_uchar) -> void {
    if (a == 0) {
        abort();
    }
    if (b == null) {
        abort();
    }
}
fn main() -> i32 {
    var index: c_uchar = 0;
    var table_p: ptr TTable_s = init();
    var work: TEntry_s = TEntry_s { num: 0 };
    var ep1: ptr TEntry_s = null;
    var tp2: ptr TTable_s = table_p;
    unsafe {
        ep1 = (&((*tp2).data[1])) as ptr TEntry_s;
    }
    inlined_wrong(ep1, 1);
    expect_func(1, (&index) as ptr c_uchar);
    inlined_wrong((&work) as ptr TEntry_s, 1);
    return 0;
}
