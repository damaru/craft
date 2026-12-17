// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/980701-1.c
// tags: portable c89 needs-libc
// c-note: parameter named ptr in dn_skipname is renamed p1 (ptr is a
// c-note: type keyword); *x = 0 through the var parameter, taking &p1,
// c-note: the pointer subtraction (via usize casts), and the global a
// c-note: accesses are in unsafe.
var a: [2]c_uchar = [0, ..];
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn ns_name_skip(var x: ptr ptr c_uchar, y: ptr c_uchar) -> i32 {
    unsafe {
        *x = null;
    }
    return 0;
}
fn dn_skipname(var p1: ptr c_uchar, eom: ptr c_uchar) -> i32 {
    var saveptr: ptr c_uchar = p1;
    var r: i32 = ns_name_skip((&p1) as ptr ptr c_uchar, eom);
    if (r == -1) {
        return -1;
    }
    unsafe {
        return ((p1 as usize) - (saveptr as usize)) as i32;
    }
}
fn main() -> i32 {
    var d: i32 = 0;
    unsafe {
        d = dn_skipname((&a[0]) as ptr c_uchar, (&a[1]) as ptr c_uchar);
    }
    if (d == 0) {
        abort();
    }
    exit(0);
    return 0;
}
