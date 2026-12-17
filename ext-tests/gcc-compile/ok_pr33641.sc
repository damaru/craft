// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr33641.c
// tags: portable c89
// c-note: the extern declarations of pe and pt become defined var globals
// c-note: (extern data declarations have no SafeC form). psd is an extern
// c-note: fn taking a function pointer and a ptr void; the (void *)(pt+pe)
// c-note: argument is the address of pt[pe] taken inside unsafe.
enum exp { one, two }
var pe: exp = exp.one;
var pt: [256]c_char = [0, ..];
extern "C" {
    fn psd(f: (ptr void) -> void, p: ptr void) -> void;
}
fn rle(e: ptr void) -> void { }
fn foo() -> void {
    var pv: ptr void = null;
    unsafe {
        pv = (&pt[(pe as i32) as usize]) as ptr void;
    }
    psd(rle, pv);
}
