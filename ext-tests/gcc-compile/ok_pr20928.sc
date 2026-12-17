// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr20928.c
// tags: portable c89
// c-note: extern struct bar_t bar has no extern-data form (TI-43), so
// c-note: it is a defined var global with a dummy field. The do-while
// c-note: is a while(true) with a null break at the tail. *p++ is
// c-note: sequenced as write then p = p + 1 inside unsafe. The a
// c-note: global is read inside unsafe.
struct bar_t {
    x: i32
}
var bar: bar_t = bar_t { x: 0 };
var a: ptr void = null;
fn foo() -> void {
    var p: ptr ptr void = null;
    unsafe {
        p = a as ptr ptr void;
    }
    while (true) {
        unsafe {
            var addr: ptr c_uchar = (&bar) as ptr c_uchar;
            var off: usize = ((1 as c_ulonglong) << (31 as c_ulonglong)) as usize;
            var tgt: ptr c_uchar = addr + off;
            *p = tgt as ptr void;
            p = p + 1;
        }
        if (p == null) {
            break;
        }
    }
}
