// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20031220-1.c
// tags: portable c89
// c-note: static inline select kept as a plain fn; extern emit/f declared.
// c-note: pointer truthiness spelled as null comparisons; the signals
// c-note: read is sequenced into a temp inside unsafe (var global).
// c-note: argument order made explicit: f() runs before the signals read.
extern "C" {
    fn emit(a: i32, b: i32) -> void;
    fn f() -> i32;
}
var signals: [5]i32 = [0, ..];
fn select(sel: i32, klass: ptr void) -> void {
    var a1: i32 = 0;
    var a2: i32 = 0;
    if (klass != null) {
        a1 = 0;
    } else {
        a1 = f();
    }
    if (sel == 0) {
        a2 = 1;
    } else {
        a2 = 0;
    }
    var sv: i32 = 0;
    unsafe {
        sv = signals[a2 as usize];
    }
    emit(a1, sv);
}
fn all(gil: ptr void, l: ptr void, icon: ptr void) -> void {
    while (l != null) {
        if (icon != null) {
            select(0, gil);
        }
    }
}
