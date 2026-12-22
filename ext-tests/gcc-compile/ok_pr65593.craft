// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr65593.c
// tags: portable c89 needs-cpp
// c-note: The #include of pr20928.c is inlined by hand. extern struct bar_t
// c-note: bar has no extern-data form (TI-43), so it is a defined var global
// c-note: with a dummy field. The do-while is a while(true) with a null
// c-note: break at the tail. *p++ is sequenced as write then p = p + 1
// c-note: inside unsafe. The a global is read inside unsafe. The dg -fpie
// c-note: option has no check-mode effect and is dropped.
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
