// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20041124-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: _Complex unsigned short has no SafeC spelling; it becomes
// c-note: struct CpxUS { re, im } and 100 + 200i fills those fields. The
// c-note: noinline attribute is dropped; reads of gs are inside unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct CpxUS { re: c_ushort, im: c_ushort }
struct S { x: CpxUS }
var gs: S = S { x: CpxUS { re: 100 as c_ushort, im: 200 as c_ushort } };
fn foo() -> S {
    unsafe {
        return gs;
    }
}
fn main() -> i32 {
    var r: S = S { x: CpxUS { re: 0 as c_ushort, im: 0 as c_ushort } };
    r = foo();
    unsafe {
        if (r.x.re != gs.x.re || r.x.im != gs.x.im) {
            abort();
        }
    }
    exit(0);
    return 0;
}
