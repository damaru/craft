// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20031124-1.c
// tags: portable c89
// c-note: the extern stop[] becomes a var global [1]c_char; the
// c-note: ptr parameter is renamed ptr_v (reserved word); the
// c-note: (void *) cast and ordering comparison are in unsafe.
var stop: [1]c_char = [0];
fn f(ptr_v: ptr void) -> i32 {
    var ge: bool = false;
    unsafe {
        var stopp: ptr void = ((&stop[0]) as ptr const c_char) as ptr void;
        ge = ptr_v >= stopp;
    }
    return ge as i32;
}
